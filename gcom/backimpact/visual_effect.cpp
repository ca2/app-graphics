#include "platform.h"
#include "user_interaction.h"
#include "gcom.h"
#include "acme/graphics/draw2d/color.h"
#include "acme/parallelization/mutex.h"
#include "acme/parallelization/synchronous_lock.h"
#include "acme/platform/keep.h"
#include "aura/graphics/draw2d/brush.h"
#include "aura/graphics/draw2d/draw2d.h"
#include "aura/graphics/draw2d/graphics_lease.h"
#include "aura/graphics/draw2d/pen.h"
#include "aura/graphics/image/image.h"
#include "aura/graphics/image/drawing.h"
#include "transition_effect.h"
#include "visual_effect.h"


#include <math.h>
#include <time.h>
#include <stdio.h>


//#ifndef APPLEOS
//#define M_PI 3.14159265358979323846
//#endif
#define RAND_MAX2 65535
int rand2()
{
   return (int) ((::i64) rand() * (::i64) RAND_MAX2 / (::i64) RAND_MAX);
}

#define rand rand2

#define VISUAL_EFFECT_STRETCH_MODE ::draw2d::e_interpolation_mode_nearest_neighbor


#undef RAND_MAX
#define RAND_MAX RAND_MAX2
#define DRAND_MAX ((::f64)RAND_MAX)


namespace backimpact
{

   class resizer :
      virtual public ::object
   {
   public:
      
      
#ifdef USE_IPP

      IppiResizeSpec_32f* pSpec = 0;
      int specSize = 0, initSize = 0, bufSize = 0;
      Ipp8u* pBuffer = 0;
      Ipp8u* pInitBuf = 0;
      Ipp32u numChannels = 3;
      IppiPoint dstOffset = { 0, 0 };
      IppStatus status = ippStsNoErr;
      IppiBorderType border = ippBorderRepl;
      IppiSize srcSize = { 0, 0 };
      IppiSize dstSize = { 0,0 };

#endif

      resizer()
      {

      }
      ~resizer()
      {
         destroy();
      }
      
      
#ifdef USE_IPP

      bool set_sizes(::i32_size sSrc, ::i32_size sDst)
      {

         if (_set_sizes(sSrc, sDst) != ippStsNoErr)
         {
            return false;
         }
         return true;
      }

      IppStatus _set_sizes(::i32_size sSrc, ::i32_size sDst)
      {
         if(srcSize.width == sSrc.cx
               && srcSize.height == sSrc.cy
               && dstSize.width == sDst.cx
               && dstSize.height == sDst.cy
           )
            return ippStsNoErr;
         destroy();
         srcSize.width = sSrc.cx;
         srcSize.height = sSrc.cy;
         dstSize.width = sDst.cx;
         dstSize.height = sDst.cy;
//         Ipp8u* pSrc,, Ipp32s srcStep, Ipp8u* pDst, IppiSize dstSize, Ipp32s dstStep
         /* Spec and init buffer sizes */
         status = ippiResizeGetSize_8u(srcSize, dstSize, ippLinear, 0, &specSize, &initSize);

         if (status != ippStsNoErr) return status;

         /* Memory allocation */
         pInitBuf = ippsMalloc_8u(initSize);
         pSpec = (IppiResizeSpec_32f*)ippsMalloc_8u(specSize);

         if (pInitBuf == NULL || pSpec == NULL)
         {
            ippsFree(pInitBuf);
            ippsFree(pSpec);
            return ippStsNoMemErr;
         }

         /* Filter initialization */
         status = ippiResizeLinearInit_8u(srcSize, dstSize, pSpec);
         ippsFree(pInitBuf);

         if (status != ippStsNoErr)
         {
            ippsFree(pSpec);
            return status;
         }

         /* work buffer i32_size */
         status = ippiResizeGetBufferSize_8u(pSpec, dstSize, numChannels, &bufSize);
         if (status != ippStsNoErr)
         {
            ippsFree(pSpec);
            return status;
         }

         pBuffer = ippsMalloc_8u(bufSize);
         if (pBuffer == NULL)
         {
            ippsFree(pSpec);
            return ippStsNoMemErr;
         }

         return ippStsNoErr;

      }
      
      #endif

      void destroy()
      {
#ifdef USE_IPP
         if (pSpec)
         {
            ippsFree(pSpec);
         }
         if (pBuffer)
         {
            ippsFree(pBuffer);
         }
#endif

         //return ::success;

      }
      


      bool do_resize(::image::image_pointer & pimageTarget, ::image::image_pointer & pimageSource)
      {

#ifdef USE_IPP
         if (!set_sizes(pimageSource->get_size(), pimageTarget->get_size()))
         {

            return false;

         }
         
         pimageSource->map_base();
         
         pimageTarget->map_base();

         /* Resize processing */
         IppStatus status = ippiResizeLinear_8u_C4R(
            pimageTarget->get_data(), pimageSource->m_pimpl->m_iScan, pimageTarget->get_data(), pimageTarget->m_pimpl->m_iScan, dstOffset, dstSize, border, 0, pSpec, pBuffer);

         return status == ippStsNoErr;
         
#else

         //auto pdraw2dgraphicsImageTarget = pimageTarget->acquire_graphics();

         auto pdraw2dgraphicsImageTarget = pimageTarget->acquire_graphics();
         
         pdraw2dgraphicsImageTarget->set_interpolation_mode(::draw2d::e_interpolation_mode_nearest_neighbor);

         {

            ::image::image_source imagesource(pimageSource);

            f64_rectangle rectangle(pimageTarget->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            auto pdraw2dgraphicsImageTarget = pimageTarget->acquire_graphics();
      
            //return 
            pdraw2dgraphicsImageTarget->draw(imagedrawing);

            return true;

         }
         
#endif
         
         
         
      }

   };

   visual_effect::visual_effect()
   {


   }


   visual_effect::~visual_effect()
   {

   }


   void visual_effect::initialize_backimpact_helper(main * pmain)
   {

      //auto estatus = 
      
      helper::initialize_backimpact_helper(pmain);

      //if (!estatus)
      //{

      //   return estatus;

      //}


#if USE_IPP

      will_use_ipp();

#endif

      //estatus = 
      
      construct_newø(m_presizer);

      //if (!estatus)
      //{

      //   return estatus;

      //}


      //return estatus;

   }




   void visual_effect::on_render_buffer(i32_rectangle_array & recta)
   {

      main * pmain = helper_get_main();

      if (!pmain)
      {

         return;

      }

      auto ptransitioneffect = pmain->get_transition_effect();

      if (!ptransitioneffect)
      {

         return;

      }

      //transition_effect * ptransitioneffect = pmain->get_transition_effect();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {

         srand((::u32) time(nullptr));

         InitialRender();

      }

      auto puserinteraction = pmain->get_user_interaction();

      puserinteraction->backimpact_get_client_rect(m_tool1.m_rectangleX);

      m_tool1.m_size.cx = m_tool1.m_rectangleX.width();

      m_tool1.m_size.cy = m_tool1.m_rectangleX.height();

      gcom * pgcom = pmain->get_gcom();

      if (pgcom->get_image(e_image_buffer) == nullptr)
      {
       
         return;

      }

      single_lock sl1Back(pgcom->m_pmutex1Back, false);

      single_lock sl2Buffer(pgcom->m_pmutex2Buffer, false);

      auto pgraphicsBack = pgcom->get_image(e_image_back)->acquire_graphics();

      auto pgraphicsBuffer = pgcom->get_image(e_image_buffer)->acquire_graphics();

      pmain->defer_check_layout();

      sl1Back.lock();

      sl2Buffer.lock();

      auto pimage1 = pgcom->get_image(e_image_temp1);

      if(!pimage1->is_ok())
      {

         return;

      }

      ::draw2d::save_context k1(pgraphicsBack);

      ::draw2d::save_context k2(pgraphicsBuffer);

      //pgraphicsBack->SelectClipRgn(nullptr);

      //pgraphicsBuffer->SelectClipRgn(nullptr);

      //m_iVisual = VisualEffectRotateEx5;
      m_iVisual = ptransitioneffect->m_iaVisual[ptransitioneffect->m_iVisual];
      //      m_iVisual = VisualEffectRotateEx5;
      switch(m_iVisual)
      {
      case VisualEffectPixelExplosion:
         RenderPixelExplosion(recta);
         break;
      case VisualEffectAlphaPixelExplosion:
         RenderAlphaPixelExplosion(recta);
         break;
      case VisualEffectPixelExplosion2:
         RenderPixelExplosion2(recta);
         break;
      case VisualEffectRotateEx8:
         RenderRotateEx8(recta);
         break;
      case VisualEffectRotateEx4:
         RenderRotateEx4(recta);
         break;
      case VisualEffectRain1:
         RenderRain1(recta);
         break;
      case VisualEffectRotateBlend:
      case VisualEffectRotateEx5:
         RenderRotateEx5(recta);
         break;
      case VisualEffectRotateEx6:
         RenderRotateEx5(recta);
         break;
      case VisualEffectRotateEx7:
         RenderRotateEx7(recta);
         break;
         //RenderRotateBlend(recta);
         //RenderNPRotatefill_rectangle_(recta);
         //RenderNPRotateTrackfill_rectangle_(recta);
         break;
      case VisualEffectNoPrecisionRotateBlend:
         RenderNPRotateBlend(recta);
         //RenderNPRotateTrackfill_rectangle_(recta);
         break;
      case VisualEffectNoPrecisionRotateColorBlend:
         RenderNPRotateColorBlend(recta);
         break;
      case VisualEffectNoPrecisionRotateTrackColorBlend:
         RenderNPRotateTrackColorBlend(recta);
         break;
      case VisualEffectRotateEx1:
         RenderRotateEx1(recta);
         break;
      case VisualEffectRotateEx2:
         RenderRotateEx2(recta);
         break;
      case VisualEffectRotateEx3:
         RenderRotateEx3(recta);
         break;
      case VisualEffectExpand4:
         RenderExpand4(recta);
         break;
      case VisualEffectExpand5:
         RenderExpand5(recta);
         break;
      case VisualEffectExpand6:
         RenderExpand5(recta);
         break;
      case VisualEffectExpand7:
         RenderExpand7(recta);
         break;
      case VisualEffectExpand8:
         RenderExpand8(recta);
         break;
      default:
         ASSERT(false);
         break;
      }

      {

         synchronous_lock synchronouslock(pgcom->m_pmutex4Transfer, DEFAULT_SYNCHRONOUS_LOCK_SUFFIX);

         auto pimageBack = pgcom->get_image(e_image_back);

         auto pimageTransfer = pgcom->get_image(e_image_transfer);

         //imageTransfer.stretch(pimageBack);

         ::image::image_source imagesource(pimageBack);

         f64_rectangle rectangle(pimageTransfer->get_size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         auto pdraw2dgraphicsImageTransfer = pimageTransfer->acquire_graphics();

         pdraw2dgraphicsImageTransfer->draw(imagedrawing);

      }

   }


   void visual_effect::RenderRotateBlend(i32_rectangle_array & recta)
   {

      auto pmain = helper_get_main();

      if (!pmain)
      {

         return;

      }

      auto ptransitioneffect = pmain->get_transition_effect();

      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;

      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);
      auto pimageBuffer = pgcom->get_image(e_image_buffer);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({ cx1, cy1 }, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }



#ifdef WINDOWS_DESKTOP

      //GdiFlush();

#endif

      {

         ::image::image_source imagesource(pimageBuffer);

         f64_rectangle rectangle(pimage3->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         auto pdraw2dgraphicsImage3 = pimage3->acquire_graphics();

         pdraw2dgraphicsImage3->draw(imagedrawing);

      }

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      ::f64 dAngleOffset = 1.0 * rand() / RAND_MAX;
      if(m_iGrowColor >= 0)
      {
         //m_iGrowColor++;
         m_dAngle += 8.3 + dAngleOffset;
         //if(m_iGrowColor >= 100)
         // m_iGrowColor = -1;
      }
      else
      {
         //m_iGrowColor--;
         m_dAngle -= 8.3 + dAngleOffset;
         //if(m_iGrowColor <= -100)
         // m_iGrowColor = 1;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage3=pimage3->map();
      ppixmapImage2->rotate(ppixmapImage3, radians(m_dAngle), 1.009);
         //pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4, m_color & ::opacity(bA));


         //// top
         //pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 - 1, 1, m_color & ::opacity(bA));
         //// left
         //pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 - 1, m_color & ::opacity(bA));
         //// bottom
         //pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 - 1, 1, m_color & ::opacity(bA));
         //// right
         //pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 2, 0, 1, cy1 - 1, m_color & ::opacity(bA));*/


      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      //auto ppixmapImage2 = pimage2->map();

      ppixmapImage2->channel_multiply(10.0 / 255.0, ::color::e_channel_opacity);

      {

         auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      //pgraphicsBack->fill_rectangle(0, 0, cx, cy, argb(255, 0, 0, 0));
      //pgraphicsBack->fill_rectangle(100, 100, cx, cy, argb(255, 255, 255, 255));

      recta.add(rectangleX);

   }


   void visual_effect::RenderNPRotateBlend(i32_rectangle_array & recta)
   {

      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;

      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();

      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();
      int cxm = cx1 / 2;
      int cym = cy1 / 2;

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }


      int s1 = rand() * 1 / RAND_MAX + 1;
      int s2 = rand() * 1 / RAND_MAX + 1;
      int s3 = rand() * 2 / RAND_MAX + 1;
      int s4 = rand() * 2 / RAND_MAX + 1;

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);





      //rgb(255, rand() * 255 / RAND_MAX,
      //rand() * 255 / RAND_MAX,
      //rand() * 255 / RAND_MAX);

      ::u8 bA = 50;

#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif
      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs


      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);



      ::f64 dAngleOffset = (20.0 * rand() / RAND_MAX) - 5.0;
      ::f64 dAngle;
      if(m_iGrowColor >= 0)
      {
         dAngle = 10.111 + dAngleOffset;
      }
      else
      {
         dAngle = -10.111 - dAngleOffset;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->rotate(ppixmapImage1, radians(dAngle), 1.009);

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

      pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4 }, m_color & ::opacity(bA));


      // top
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 - 1, 1 }, m_color & ::opacity(bA));
      // left
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 - 1 }, m_color & ::opacity(bA));
      // bottom
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 - 1, 1 }, m_color & ::opacity(bA));
      // right
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 2, 0, 1, cy1 - 1 }, m_color & ::opacity(bA));


      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      /*BLENDFUNCTION bf;

      bf.BlendOp     = AC_SRC_OVER;
      bf.BlendFlags  = 0;
      bf.SourceConstantAlpha = 10;
      //   bf.AlphaFormat = AC_SRC_ALPHA;
      bf.AlphaFormat = 0;*/
      //auto ppixmapImage2=pimage2->map();
      ppixmapImage2->channel_multiply(10.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         f64_rectangle rectangle(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle (pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::RenderNPRotateColorBlend(i32_rectangle_array & recta)
   {
      
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();

      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();
      int cxm = cx1 / 2;
      int cym = cy1 / 2;

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }


      int s1 = rand() * 1 / RAND_MAX + 1;
      int s2 = rand() * 1 / RAND_MAX + 1;
      int s3 = rand() * 2 / RAND_MAX + 1;
      int s4 = rand() * 2 / RAND_MAX + 1;

      int c1 = rand() * (cx1 - 10) / RAND_MAX + 1;
      int c2 = rand() * (cy1 - 10) / RAND_MAX + 1;
      int c3 = rand() * 10 / RAND_MAX + 1;
      int c4 = rand() * 10 / RAND_MAX + 1;

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);





//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

      ::u8 bA = 50;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs


      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);



      ::f64 dAngleOffset = (20.0 * rand() / RAND_MAX) - 5.0;
      ::f64 dAngle;
      if(m_iGrowColor >= 0)
      {
         dAngle = 10.111 + dAngleOffset;
      }
      else
      {
         dAngle = -10.111 - dAngleOffset;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->rotate(ppixmapImage1, radians(dAngle), 1.009);

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

      pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4 }, m_color & ::opacity(bA));


      // top
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 - 1, 1 }, m_color & ::opacity(bA));
      // left
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 - 1 }, m_color & ::opacity(bA));
      // bottom
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 - 1, 1 }, m_color & ::opacity(bA));
      // right
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 2, 0, 1, cy1 - 1 }, m_color & ::opacity(bA));


      pdraw2dgraphicsImage1->fill_rectangle({ c1, c2, c3, c4 }, m_color & ::opacity(bA));

      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - c1, cy1 - c2, c3, c4 }, m_color & ::opacity(bA));

      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/
      //auto ppixmapImage2=pimage2->map();
      ppixmapImage2->channel_multiply(10.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         f64_rectangle rectangle(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::RenderNPRotateTrackColorBlend(i32_rectangle_array & recta)
   {
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();

      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();
      int cxm = cx1 / 2;
      int cym = cy1 / 2;

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }

      int s1 = rand() * 1 / RAND_MAX + 1;
      int s2 = rand() * 1 / RAND_MAX + 1;
      int s3 = rand() * 2 / RAND_MAX + 1;
      int s4 = rand() * 2 / RAND_MAX + 1;

      m_rndgrowVelocity.Step();
      if(m_rndgrowDirectionLatency.Step())
      {
         m_dDirection = ((int) m_dDirection % 360);
         m_dDirectionAddUp = 4.0 * rand() / RAND_MAX - 2.0;

      }
      m_dDirection += m_dDirectionAddUp;

      ::f64 dcos = ::cos(m_dDirection * M_PI / 180.0);
      ::f64 dsin = ::sin(m_dDirection * M_PI / 180.0);

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      m_pointColorTrack.x += (int)(fabs(m_rndgrowVelocity.i) * dcos);
      m_pointColorTrack.y += (int)(fabs(m_rndgrowVelocity.i) * dsin);

      if(m_pointColorTrack.x > cx1 - 10)
      {
         //      m_dDirection += 180 + ((int) m_dDirection % 360);
         m_dDirection = -m_dDirection;
      }
      else if(m_pointColorTrack.y > cy1 - 10)
      {
         //    m_dDirection += 180 + ((int) m_dDirection % 360);
         m_dDirection = -m_dDirection;
      }
      else if(m_pointColorTrack.x < 0)
      {
         //  m_dDirection += 180 + ((int) m_dDirection % 360);
         m_dDirection = -m_dDirection;
      }
      else if(m_pointColorTrack.y < 0)
      {
         //m_dDirection += 180 + ((int) m_dDirection % 360);
         m_dDirection = -m_dDirection;
      }

      if(m_pointColorTrack.x > cx1 - 10)
      {
         m_pointColorTrack.x = cx1 - 10;
      }
      else if(m_pointColorTrack.x < 0)
      {
         m_pointColorTrack.x = 0;
      }

      if(m_pointColorTrack.y > cy1 - 10)
      {
         m_pointColorTrack.y = cy1 - 10;
      }
      else if(m_pointColorTrack.y < 0)
      {
         m_pointColorTrack.y = 0;
      }


//
//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

      ::u8 bA = 50;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
      int c3 = rand() * 10 / RAND_MAX + 1;
//         int c4 = rand() * 10 / RAND_MAX + 1;


      ::f64 dAngleOffset = (20.0 * rand() / RAND_MAX) - 5.0;
      ::f64 dAngle;
      if(m_iGrowColor >= 0)
      {


         dAngle = 10.111 + dAngleOffset;
      }
      else
      {

         dAngle = -10.111 - dAngleOffset;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->rotate(ppixmapImage1, radians(dAngle), 1.009);

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

      pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4 }, m_color & ::opacity(bA));


      // top
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 - 1, 1 }, m_color & ::opacity(bA));
      // left
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 - 1 }, m_color & ::opacity(bA));
      // bottom
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 - 1, 1 }, m_color & ::opacity(bA));
      // right
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 2, 0, 1, cy1 - 1 }, m_color & ::opacity(bA));


      {
         int x1 = m_pointColorTrack.x;
         int y1 = m_pointColorTrack.y;
         int x2 = cx1 - x1;
         int y2 = cy1 - y1;

         auto pbrush = createø < ::draw2d::brush >();

         pbrush->create_solid(m_color.opaque());

         pdraw2dgraphicsImage1->set(pbrush);
         //pdraw2dgraphicsImage1->fill_rectangle({ x, y, c3, c4, m_color & ::opacity(bA));
         //pdraw2dgraphicsImage1->fill_rectangle({ cx1 - x, cy1 - y, c3, c4, m_color & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_ellipse(x1, y1, x1 + c3, y1 + c3);
         pdraw2dgraphicsImage1->fill_ellipse(x2 - c3, y2 - c3, x2, y2);
      }

      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      ppixmapImage2->channel_multiply(10.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::InitialRender()
   {

      m_tool1.m_iPage = 0;

      main * pmain = helper_get_main();

      user_interaction * puserinteraction = pmain->get_user_interaction();

      ::i32_rectangle rectangleX;

      puserinteraction->backimpact_get_client_rect(rectangleX);

      m_tool1.m_rectangleX = rectangleX;

      int cx = rectangleX.width();

      int cy = rectangleX.height();

      gcom * pgcom = pmain->get_gcom();

      if (pgcom->get_image(e_image_buffer))
         return;

      single_lock sl1Back(pgcom->m_pmutex1Back, false);

      single_lock sl2Buffer(pgcom->m_pmutex2Buffer, false);

      auto pimageBack = pgcom->get_image(e_image_back);

      auto pimageBuffer = pgcom->get_image(e_image_buffer);

      ::draw2d::graphics_pointer pgraphicsBack = pimageBack->acquire_graphics();

      auto pgraphicsBuffer = pimageBuffer->acquire_graphics();

      sl1Back.lock();

      sl2Buffer.lock();

      ::draw2d::save_context k1(pgraphicsBack);
      ::draw2d::save_context k2(pgraphicsBuffer);
      //pgraphicsBack->SelectClipRgn(nullptr);
      //pgraphicsBuffer->SelectClipRgn(nullptr);

      {

         ::image::image_source imagesource(pgraphicsBuffer);

         auto rectangle = f64_rectangle_dimension(0, 0, cx, cy);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pgraphicsBack->draw(imagedrawing);

      }



      auto pimage1 = pgcom->get_image(e_image_temp1);
//         auto pimageBuffer = pgcom->get_image(e_image_buffer);
      auto pimage2 = pgcom->get_image(e_image_temp2);
//         auto pimageTransfer = pgcom->get_image(e_image_transfer);


      int cx1 = cx / 4 + 1;
      int cy1 = cy / 4 + 1;


      if(m_iVisual == VisualEffectRotateEx5)
      {
         cx1 = cx / 5;
         cy1 = cy / 5;
      }

      pimage1->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      pimage2->create_as_descriptor({cx, cy}, m_pdraw2ddomain);

      auto ppixmapImage1=pimage1->map();

      m_explosion.create(cx1, cy1, ppixmapImage1->scan_size(), ppixmapImage1->color_indexes());
      m_explosion.Reset();


      i32_point      m_pointColorTrack;

      m_rndgrowVelocity.i = 0;
      m_rndgrowVelocity.lbound = 1;
      m_rndgrowVelocity.maxlbound = 1;
      m_rndgrowVelocity.maxubound = 5;
      m_dDirection = 360.0 * rand() / RAND_MAX;
      m_dDirectionAddUp = 0.5;
      m_rndgrowDirectionLatency.i = 0;
      m_rndgrowDirectionLatency.lbound = 0;
      m_rndgrowDirectionLatency.maxlbound = 50;
      m_rndgrowDirectionLatency.maxubound = 100;

      m_colortrack1a.set_size(12);
      for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.i = 0;
         ct1.m_rndgrowVelocity.lbound = 1;
         ct1.m_rndgrowVelocity.maxlbound = 1;
         ct1.m_rndgrowVelocity.maxubound = 5;
         ct1.m_dDirection = 360.0 * rand() / RAND_MAX;
         ct1.m_dDirectionAddUp = 0.5;
         ct1.m_rndgrowDirectionLatency.i = 0;
         ct1.m_rndgrowDirectionLatency.lbound = 0;
         ct1.m_rndgrowDirectionLatency.maxlbound = 50;
         ct1.m_rndgrowDirectionLatency.maxubound = 100;
      }

      m_rndgrowAngleOffsetLatency.i = 0;
      m_rndgrowAngleOffsetLatency.lbound = 0;
      m_rndgrowAngleOffsetLatency.maxlbound = 100;
      m_rndgrowAngleOffsetLatency.maxubound = 200;

      m_dAngle = 0.0;

   }

   int visual_effect::get_effect_count()
   {
      return (int) VisualEffectEnd;
   }

   void visual_effect::StepGrow001(
   ::color::color & color,
   int & iGrowColor,
   int & iGrowMax)
   {
      ::f64 dH;
      ::f64 dL;
      ::f64 dS;
      color.get_hls(dH, dL, dS);
      dL = 0.7;
      dS = 0.7;
      if(iGrowColor >= 0)
      {
         iGrowColor++;
         if(iGrowMax <= 0)
         {
            iGrowMax = 100 * rand() / RAND_MAX + 20;
         }
         else if(iGrowMax > 120)
         {
            iGrowMax = 120;
         }
         if(iGrowColor > iGrowMax)
            iGrowColor = -1;

         dH += rand() * 0.003 / DRAND_MAX;

         if(dH >= 1.0)
         {
            dH = 1.0;
            iGrowColor = -1;
         }
      }
      else
      {
         iGrowColor--;
         if(iGrowMax >= 0)
         {
            iGrowMax = -100 * rand() / RAND_MAX - 20;
         }
         else if(iGrowMax < -120)
         {
            iGrowMax = -120;
         }
         if(iGrowColor < iGrowMax)
            iGrowColor = 1;

         dH -= rand() * 0.003 / DRAND_MAX;

         if(dH < 0.0)
         {
            dH = 0.0;
            iGrowColor = 1;
         }
      }

      color.set_hls(dH, dL, dS);

   }

   void visual_effect::StepGrow034(
   ::color::color & color,
   int & iGrowColor,
   int & iGrowMax)
   {
      ::f64 dH;
      ::f64 dL;
      ::f64 dS;
      color.get_hls(dH, dL, dS);
      dL = 0.7;
      dS = 0.7;
      if(iGrowColor >= 0)
      {
         iGrowColor++;
         if(iGrowMax <= 0)
         {
            iGrowMax = 100 * rand() / RAND_MAX + 20;
         }
         else if(iGrowMax > 120)
         {
            iGrowMax = 120;
         }
         if(iGrowColor > iGrowMax)
            iGrowColor = -1;

         dH += rand() * 0.003 / RAND_MAX;

         if(dH >= 1.0)
         {
            dH = 1.0;
            iGrowColor = -1;
         }
      }
      else
      {
         iGrowColor--;
         if(iGrowMax >= 0)
         {
            iGrowMax = -100 * rand() / RAND_MAX - 20;
         }
         else if(iGrowMax < -120)
         {
            iGrowMax = -120;
         }
         if(iGrowColor < iGrowMax)
            iGrowColor = 1;

         dH -= rand() * 0.003 / RAND_MAX;

         if(dH < 0.0)
         {
            dH = 0.0;
            iGrowColor = 1;
         }
      }

      color.set_hls(dH, dL, dS);

   }

   void visual_effect::StepGrow001(
   ::color::color & color,
   int & iGrowColor,
   int & iGrowMax,
   bool & bGrowColor)
   {
      ::f64 dH;
      ::f64 dL;
      ::f64 dS;
      color.get_hls(dH, dL, dS);
      dL = 0.7;
      dS = 0.7;
      if(iGrowColor >= 0)
      {
         bGrowColor = false;
         iGrowColor++;
         if(iGrowMax <= 0)
         {
            iGrowMax = 100 * rand() / RAND_MAX + 20;
         }
         else if(iGrowMax > 120)
         {
            iGrowMax = 120;
         }
         if(iGrowColor > iGrowMax)
         {
            bGrowColor = true;
            iGrowColor = -1;
         }

         dH += rand() * 0.003 / RAND_MAX;

         if(dH >= 1.0)
         {
            dH = 1.0;
            iGrowColor = -1;
            bGrowColor = true;
         }
      }
      else
      {
         bGrowColor = false;
         iGrowColor--;
         if(iGrowMax >= 0)
         {
            iGrowMax = -100 * rand() / RAND_MAX - 20;
         }
         else if(iGrowMax < -120)
         {
            iGrowMax = -120;
         }
         if(iGrowColor < iGrowMax)
         {
            bGrowColor = true;
            iGrowColor = 1;
         }

         dH -= rand() * 0.003 / RAND_MAX;

         if(dH < 0.0)
         {
            dH = 0.0;
            iGrowColor = 1;
            bGrowColor = true;
         }
      }

      color.set_hls(dH, dL, dS);

   }


   bool visual_effect::random_grow::Step()
   {
      bool b = false;

      if(i >= 0)
      {
         i++;
         if(imax <= 0)
         {
            ASSERT(maxubound >= 0);
            ASSERT(maxlbound >= 0);
            imax = (maxubound - maxlbound) * rand() / RAND_MAX + maxlbound;
         }
         else if(imax > maxubound)
         {
            imax = maxubound;
         }
         if(i > imax)
         {
            i = -lbound;
            b = true;
         }

      }
      else
      {
         i--;
         if(imax >= 0)
         {
            ASSERT(maxubound >= 0);
            ASSERT(maxlbound >= 0);
            imax = (maxlbound - maxubound) * rand() / RAND_MAX - maxlbound;
         }
         else if(imax < -maxubound)
         {
            imax = -maxubound;
         }
         if(i < imax)
         {
            i = lbound;
            b = true;
         }
      }
      return b;
   }
   
   void visual_effect::RenderRotateEx1(i32_rectangle_array & recta)
   {
      
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;

      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();

      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();
      int cxm = cx1 / 2;
      int cym = cy1 / 2;

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }

      int s1 = rand() * 1 / RAND_MAX + 1;
      int s2 = rand() * 1 / RAND_MAX + 1;
      int s3 = rand() * 2 / RAND_MAX + 1;
      int s4 = rand() * 2 / RAND_MAX + 1;

      m_rndgrowVelocity.Step();
      if(m_rndgrowDirectionLatency.Step())
      {
         m_dDirection = ((int) m_dDirection % 360);
         m_dDirectionAddUp = 4.0 * rand() / RAND_MAX - 2.0;

      }
      m_dDirection += m_dDirectionAddUp;

      ::f64 dcos = ::cos(m_dDirection * M_PI / 180.0);
      ::f64 dsin = ::sin(m_dDirection * M_PI / 180.0);

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      ::color::color colorStrong = m_color;

      ::f64 dH;
      ::f64 dL;
      ::f64 dS;
      colorStrong.get_hls(dH, dL, dS);
      dL = 0.3;
      dS = 0.8;
      colorStrong.set_hls(dH, dL, dS);




      m_pointColorTrack.x += (int)(fabs(m_rndgrowVelocity.i) * dcos);
      m_pointColorTrack.y += (int)(fabs(m_rndgrowVelocity.i) * dsin);

      if(m_pointColorTrack.x > cx1 - 10)
      {
         m_dDirection += 180 + ((int) m_dDirection % 360);
      }
      else if(m_pointColorTrack.y > cy1 - 10)
      {
         m_dDirection += 180 + ((int) m_dDirection % 360);
      }
      else if(m_pointColorTrack.x < 0)
      {
         m_dDirection += 180 + ((int) m_dDirection % 360);
      }
      else if(m_pointColorTrack.y < 0)
      {
         m_dDirection += 180 + ((int) m_dDirection % 360);
      }

      if(m_pointColorTrack.x > cx1 - 10)
      {
         m_pointColorTrack.x = cx1 - 10;
      }
      else if(m_pointColorTrack.x < 0)
      {
         m_pointColorTrack.x = 0;
      }

      if(m_pointColorTrack.y > cy1 - 10)
      {
         m_pointColorTrack.y = cy1 - 10;
      }
      else if(m_pointColorTrack.y < 0)
      {
         m_pointColorTrack.y = 0;
      }



//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

      ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
      int c3 = rand() * 10 / RAND_MAX + 1;
//         int c4 = rand() * 10 / RAND_MAX + 1;


      ::f64 dAngleOffset = (20.0 * rand() / RAND_MAX) - 5.0;
      ::f64 dAngle;
      if(m_iGrowColor >= 0)
      {


         dAngle = 10.111 + dAngleOffset;
      }
      else
      {

         dAngle = -10.111 - dAngleOffset;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->rotate(ppixmapImage1, radians(dAngle), 1.009);
      //pimage2->rotate(pimage1, dAngle, 0.9);
      //pimage2->Paste(pimage1);

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

      pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4 }, m_color & ::opacity(bA));


      // top
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 - 1, 1 }, m_color & ::opacity(bA));
      // left
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 - 1 }, m_color & ::opacity(bA));
      // bottom
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 - 1, 1 }, m_color & ::opacity(bA));
      // right
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 2, 0, 1, cy1 - 1 }, m_color & ::opacity(bA));

      auto pdraw2dgraphicsImage2 = pimage2->acquire_graphics();


      {
         int d = c3;
         int r = d / 2;
         int x1 = m_pointColorTrack.x - r;
         int y1 = m_pointColorTrack.y - r;
         int x2 = cx1 - x1 - r;
         int y2 = cy1 - y1 - r;
         auto pbrush = createø < ::draw2d::brush >();
         pbrush->create_solid(colorStrong.opaque());
         pdraw2dgraphicsImage2->set(pbrush);
         //pdraw2dgraphicsImage1->fill_rectangle({ x, y, c3, c4, m_color & ::opacity(bA));
         //pdraw2dgraphicsImage1->fill_rectangle({ cx1 - x, cy1 - y, c3, c4, m_color & ::opacity(bA));
         pdraw2dgraphicsImage2->fill_ellipse(x1, y1, x1 + d, y1 + d);
         pdraw2dgraphicsImage2->fill_ellipse(x2 - d, y1, x2, y1 + d);
         pdraw2dgraphicsImage2->fill_ellipse(x1, y2 - d, x1 + d, y2);
         pdraw2dgraphicsImage2->fill_ellipse(x2 - d, y2 - d, x2, y2);
      }

      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/
      //auto ppixmapImage2=pimage2->map();
      ppixmapImage2->channel_multiply(10.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagedrawing);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::RenderRotateEx2(i32_rectangle_array & recta)
   {

      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }



      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }


      ::i32_rectangle rcTrackBox;

      rcTrackBox.left   = cx1 * 4 / 9;
      rcTrackBox.top    = cy1 * 4 / 9;
      rcTrackBox.right  = cx1 - rcTrackBox.left;
      rcTrackBox.bottom = cy1 - rcTrackBox.top;

      for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.Step();
         TrackDirection001(
         ct1.m_dDirection,
         ct1.m_dDirectionAddUp,
         ct1.m_rndgrowDirectionLatency);
         ct1.m_dCos = ::cos(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_dSin = ::sin(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_pointColorTrack.x += (int)(fabs(ct1.m_rndgrowVelocity.i) * ct1.m_dCos);
         ct1.m_pointColorTrack.y += (int)(fabs(ct1.m_rndgrowVelocity.i) * ct1.m_dSin);
         Constraint001(
         ct1.m_pointColorTrack,
         rcTrackBox,
         ct1.m_dDirection);
         ct1.m_dSize = rand() * 5 / RAND_MAX + 1;
      }

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      StepGrow001(
      m_color2,
      m_iGrowColor2,
      m_iGrowMax2);

      StepGrow001(
      m_color3,
      m_iGrowColor3,
      m_iGrowMax3);

      StepGrow001(
      m_color4,
      m_iGrowColor4,
      m_iGrowMax4);

      ::color::color colorStrong1 = m_color;
      ::color::color colorStrong2 = m_color2;
      ::color::color colorStrong3 = m_color3;
      ::color::color colorStrong4 = m_color4;
      ::color::color colorStrong5;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.3;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong2.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.5;
         colorStrong2.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong2.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong3.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong4.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong4.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong4.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.5;
         colorStrong5.set_hls(dH, dL, dS);
      }



//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

//         ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
//         int c4 = rand() * 10 / RAND_MAX + 1;


      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 0)
      {
         m_dAngleOffsetAddUp = (4.0 * rand() / RAND_MAX) - 2.0;
      }
      m_dAngleOffset += m_dAngleOffsetAddUp;
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

      ::f64 dAngleOffset = m_dAngleOffset;
      ::f64 dAngle;
      if(m_iGrowColor >= 0)
      {


         dAngle = 0.111 + dAngleOffset;
      }
      else
      {

         dAngle = -0.111 - dAngleOffset;
      }
      //pimage2->rotate(pimage1, dAngle, 1.009);
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->Rotate034(ppixmapImage1, dAngle, 0.8);
      //pimage2->Paste(pimage1);
      //   pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4}, m_color & ::opacity(bA));


      // top
      /*pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 - 1, 1}, m_color & ::opacity(bA));
      // left
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 - 1}, m_color & ::opacity(bA));
      // bottom
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 - 1, 1}, m_color & ::opacity(bA));
      // right
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 2, 0, 1, cy1 - 1}, m_color & ::opacity(bA));*/


      {
         auto ppen1 = createø < ::draw2d::pen > ();
         ppen1->create_solid(1.0, colorStrong1.opaque());
         ::draw2d::brush_pointer brush1(e_create, this);
         brush1->create_solid(colorStrong1.opaque());
         auto ppen2 = createø < ::draw2d::pen > ();
         ppen2->create_solid(1.0, colorStrong2.opaque());
         ::draw2d::brush_pointer brush2(e_create, this);
         brush2->create_solid(colorStrong2.opaque());
         auto ppen3 = createø < ::draw2d::pen > ();
         ppen3->create_solid(1.0, colorStrong3.opaque());
         ::draw2d::brush_pointer brush3(e_create, this);
         brush3->create_solid(colorStrong3.opaque());
         auto ppen4 = createø < ::draw2d::pen > ();
         ppen4->create_solid(1.0, colorStrong4.opaque());
         ::draw2d::brush_pointer brush4(e_create, this);
         brush4->create_solid(colorStrong4.opaque());
         auto ppen5 = createø < ::draw2d::pen > ();
         ppen5->create_solid(1.0, colorStrong5.opaque());
         ::draw2d::brush_pointer brush5(e_create, this);
         brush5->create_solid(colorStrong5.opaque());

         auto pdraw2dgraphicsImage2 = pimage2->acquire_graphics();

         for(int i = 0; i < m_colortrack1a.get_size(); i++)
         {
            color_track1 & ct1 = m_colortrack1a[i];
            int x1 = ct1.m_pointColorTrack.x;
            int y1 = ct1.m_pointColorTrack.y;
            int d = (int) ct1.m_dSize;
            switch(i % 5)
            {
            case 0:
            {
               pdraw2dgraphicsImage2->set(brush1);
               pdraw2dgraphicsImage2->set(ppen1);
            }
            break;
            case 1:
            {
               pdraw2dgraphicsImage2->set(brush2);
               pdraw2dgraphicsImage2->set(ppen2);
            }
            break;
            case 2:
            {
               pdraw2dgraphicsImage2->set(brush3);
               pdraw2dgraphicsImage2->set(ppen3);
            }
            case 3:
            {
               pdraw2dgraphicsImage2->set(brush4);
               pdraw2dgraphicsImage2->set(ppen4);
            }
            case 4:
            {
               pdraw2dgraphicsImage2->set(brush5);
               pdraw2dgraphicsImage2->set(ppen5);
            }
            break;
            }
            pdraw2dgraphicsImage2->ellipse(x1, y1, x1 + d, y1 + d);
         }

      }

      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      ppixmapImage2->channel_multiply(0.7, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::Constraint001(i32_point & point, const ::i32_rectangle & rectangle, ::f64 & direction)
   {
      if(point.x > rectangle.right)
      {
         direction  += 180 + ((int) direction  % 360);
      }
      else if(point.y > rectangle.bottom)
      {
         direction  += 180 + ((int) direction  % 360);
      }
      else if(point.x < rectangle.left)
      {
         direction  += 180 + ((int) direction  % 360);
      }
      else if(point.y < rectangle.top)
      {
         direction  += 180 + ((int) direction  % 360);
      }

      if(point.x > rectangle.right)
      {
         point.x = rectangle.right;
      }
      else if(point.x < rectangle.left)
      {
         point.x = rectangle.left;
      }

      if(point.y > rectangle.bottom)
      {
         point.y = rectangle.bottom;
      }
      else if(point.y < rectangle.top)
      {
         point.y = rectangle.top;
      }

   }
   void visual_effect::TrackDirection001(::f64 &direction, ::f64 & directionAddUp, random_grow & randomgrow)
   {
      if(randomgrow.Step())
      {
         direction = ((int) direction % 360);
         directionAddUp = 4.0 * rand() / RAND_MAX - 2.0;

      }
      direction += directionAddUp;
   }


   void visual_effect::RenderRotateEx3(i32_rectangle_array & recta)
   {

      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }



      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }


//         int s1 = rand() * 1 / RAND_MAX + 1;
//         int s2 = rand() * 1 / RAND_MAX + 1;
//         int s3 = rand() * 2 / RAND_MAX + 1;
//         int s4 = rand() * 2 / RAND_MAX + 1;

      ::i32_rectangle rcTrackBox;

      rcTrackBox.left   = 1;
      rcTrackBox.top    = 1;
      rcTrackBox.right  = cx1 - 1 - rcTrackBox.left;
      rcTrackBox.bottom = cy1 - 1 - rcTrackBox.top;

      ::i32_rectangle rcTrackBox2;

      rcTrackBox2.left   = 0;
      rcTrackBox2.top    = 0;
      rcTrackBox2.right  = cx1 - 1 - rcTrackBox2.left;
      rcTrackBox2.bottom = cy1 - 1 - rcTrackBox2.top;

      /*for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.Step();
         TrackDirection001(
            ct1.m_dDirection,
            ct1.m_dDirectionAddUp,
            ct1.m_rndgrowDirectionLatency);
         ct1.m_dCos = ::cos(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_dSin = ::sin(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_pointColorTrack.x += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dCos;
         ct1.m_pointColorTrack.y += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dSin;
         Constraint001(
            ct1.m_pointColorTrack,
            rcTrackBox,
            rcTrackBox2,
            ct1.m_dDirection);
         ct1.m_dSize = rand() * 5 / RAND_MAX + 1;
      }*/

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      StepGrow001(
      m_color2,
      m_iGrowColor2,
      m_iGrowMax2);

      StepGrow001(
      m_color3,
      m_iGrowColor3,
      m_iGrowMax3);

      StepGrow001(
      m_color4,
      m_iGrowColor4,
      m_iGrowMax4);

      ::color::color colorStrong1 = m_color;
      ::color::color colorStrong3 = m_color2;
      ::color::color colorStrong5 = m_color3;
      ::color::color colorStrong7 = m_color4;
      ::color::color colorStrong2;
      ::color::color colorStrong4;
      ::color::color colorStrong6;
      ::color::color colorStrong8;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong2.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong3.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.9;
         colorStrong4.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong5.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong6.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong7.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong8.set_hls(dH, dL, dS);
      }
//
//
//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

      ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
//         int c4 = rand() * 10 / RAND_MAX + 1;


      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 0)
      {
         m_dAngleOffsetAddUp = (4.0 * rand() / RAND_MAX) - 2.0;
      }
      m_dAngleOffset += m_dAngleOffsetAddUp;
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

      ::f64 dAngleOffset = m_dAngleOffset;
      ::f64 dAngle;
      if(m_iGrowColor >= 0)
      {
         dAngle = 0.111 + dAngleOffset;
      }
      else
      {

         dAngle = -0.111 - dAngleOffset;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->rotate(ppixmapImage1, radians(dAngle), 1.05);
      //pimage2->rotate(pimage1, dAngle, 1.009);
      //pimage2->Paste(pimage1);
      //pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4, m_color & ::opacity(bA));

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

      // top
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1 }, colorStrong1 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1 }, colorStrong2 & ::opacity(bA));
      // left
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2 }, colorStrong3 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1 }, colorStrong4 & ::opacity(bA));
      // bottom
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1 }, colorStrong5 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1 }, colorStrong6 & ::opacity(bA));
      // right
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2 }, colorStrong7 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1 }, colorStrong8 & ::opacity(bA));


      /*   {
            ::draw2d::pen_pointer ppen1(get_app(), PS_SOLID, 0, colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush1(get_app(), colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen2(get_app(), PS_SOLID, 0, colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush2(get_app(), colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen3(get_app(), PS_SOLID, 0, colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush3(get_app(), colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen4(get_app(), PS_SOLID, 0, colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush4(get_app(), colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen5(get_app(), PS_SOLID, 0, colorStrong5.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush5(get_app(), colorStrong5.get_rgb() | (255 << 24));
            for(int i = 0; i < m_colortrack1a.get_size(); i++)
            {
               color_track1 & ct1 = m_colortrack1a[i];
               int x1 = ct1.m_pointColorTrack.x;
               int y1 = ct1.m_pointColorTrack.y;
               int d = ct1.m_dSize;
               switch(i % 5)
               {
               case 0:
                  {
                     pdraw2dgraphicsImage1->set(brush1);
                     pdraw2dgraphicsImage1->set(ppen1);
                  }
                  break;
               case 1:
                  {
                     pdraw2dgraphicsImage1->set(brush2);
                     pdraw2dgraphicsImage1->set(ppen2);
                  }
                  break;
               case 2:
                  {
                     pdraw2dgraphicsImage1->set(brush3);
                     pdraw2dgraphicsImage1->set(ppen3);
                  }
               case 3:
                  {
                     pdraw2dgraphicsImage1->set(brush4);
                     pdraw2dgraphicsImage1->set(ppen4);
                  }
               case 4:
                  {
                     pdraw2dgraphicsImage1->set(brush5);
                     pdraw2dgraphicsImage1->set(ppen5);
                  }
                  break;
               }
               pdraw2dgraphicsImage1->rectangle(x1, y1, x1 + d, y1 + d);
            }

         }*/



      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      ppixmapImage2->channel_multiply(10.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::Constraint001(i32_point & point, const ::i32_rectangle * lpcrectIn,
   const ::i32_rectangle * lpcrectOut, ::f64 & direction)
   {

      ::i32_rectangle rectangleIn(*lpcrectIn);

      if(rectangleIn.contains(point))
      {

         auto pointCenter = rectangleIn.center();

         direction  += 180 + ((int) direction  % 360);

         if(point.x > pointCenter.x)
         {
            point.x = rectangleIn.right;
         }
         else
         {
            point.x = rectangleIn.left;
         }

         if(point.y > pointCenter.y)
         {
            point.y = rectangleIn.bottom;
         }
         else
         {
            point.y = rectangleIn.left;
         }
      }

      if(point.x > lpcrectOut->right)
      {
         direction  += 180 + ((int) direction  % 360);
      }
      else if(point.y > lpcrectOut->bottom)
      {
         direction  += 180 + ((int) direction  % 360);
      }
      else if(point.x < lpcrectOut->left)
      {
         direction  += 180 + ((int) direction  % 360);
      }
      else if(point.y < lpcrectOut->top)
      {
         direction  += 180 + ((int) direction  % 360);
      }

      if(point.x > lpcrectOut->right)
      {
         point.x = lpcrectOut->right;
      }
      else if(point.x < lpcrectOut->left)
      {
         point.x = lpcrectOut->left;
      }

      if(point.y > lpcrectOut->bottom)
      {
         point.y = lpcrectOut->bottom;
      }
      else if(point.y < lpcrectOut->top)
      {
         point.y = lpcrectOut->top;
      }

   }


   void visual_effect::RenderRotateEx4(i32_rectangle_array & recta)
   {
      
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }



      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();
      
      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }


//         int s1 = rand() * 1 / RAND_MAX + 1;
//         int s2 = rand() * 1 / RAND_MAX + 1;
//         int s3 = rand() * 2 / RAND_MAX + 1;
//         int s4 = rand() * 2 / RAND_MAX + 1;

      ::i32_rectangle rcTrackBox;

      rcTrackBox.left   = 1;
      rcTrackBox.top    = 1;
      rcTrackBox.right  = cx1 - 1 - rcTrackBox.left;
      rcTrackBox.bottom = cy1 - 1 - rcTrackBox.top;

      ::i32_rectangle rcTrackBox2;

      rcTrackBox2.left   = 0;
      rcTrackBox2.top    = 0;
      rcTrackBox2.right  = cx1 - 1 - rcTrackBox2.left;
      rcTrackBox2.bottom = cy1 - 1 - rcTrackBox2.top;

      /*for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.Step();
         TrackDirection001(
            ct1.m_dDirection,
            ct1.m_dDirectionAddUp,
            ct1.m_rndgrowDirectionLatency);
         ct1.m_dCos = ::cos(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_dSin = ::sin(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_pointColorTrack.x += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dCos;
         ct1.m_pointColorTrack.y += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dSin;
         Constraint001(
            ct1.m_pointColorTrack,
            rcTrackBox,
            rcTrackBox2,
            ct1.m_dDirection);
         ct1.m_dSize = rand() * 5 / RAND_MAX + 1;
      }*/

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      StepGrow001(
      m_color2,
      m_iGrowColor2,
      m_iGrowMax2);

      StepGrow001(
      m_color3,
      m_iGrowColor3,
      m_iGrowMax3);

      StepGrow001(
      m_color4,
      m_iGrowColor4,
      m_iGrowMax4);

      ::color::color colorStrong1 = m_color;
      ::color::color colorStrong3 = m_color2;
      ::color::color colorStrong5 = m_color3;
      ::color::color colorStrong7 = m_color4;
      ::color::color colorStrong2;
      ::color::color colorStrong4;
      ::color::color colorStrong6;
      ::color::color colorStrong8;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.3;
         dS = 0.1;
         colorStrong2.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong3.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.9;
         colorStrong4.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong5.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong6.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong7.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong8.set_hls(dH, dL, dS);
      }


//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

      ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      if(m_bGrowColor0)
      {
         //pdraw2dgraphicsImage1->fill_rectangle(0, 0, cx1, cy1, colorStrong1.get_rgb() | (255 << 24));
      }

      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
//         int c4 = rand() * 10 / RAND_MAX + 1;


      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 1)
      {
         m_dAngleOffsetAddUp = (5.1 * rand() / RAND_MAX) - 2.05;
      }
      ::f64 dOffset3 = (1.0 * rand() / RAND_MAX) - .5;
      m_dAngleOffset += minimum(10.0, minimum(2.0, m_dAngleOffsetAddUp + dOffset3));
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

//         ::f64 dAngleOffset = m_dAngleOffset;
      ::f64 dAngle;
      if(m_rndgrowAngleOffsetLatency.i > 50)
      {
         //dAngle = 10.111 + dAngleOffset;
         dAngle = m_dAngleOffset;
      }
      else
      {

         //dAngle = -10.111 - dAngleOffset;
         dAngle = -m_dAngleOffset;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->rotate(ppixmapImage1, radians(dAngle), 1.09);
      //pimage2->rotate(pimage1, dAngle, 1.009);
      //pimage2->Paste(pimage1);
      //pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4, m_color & ::opacity(bA));


      // top
      /*   pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong1 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
         // left
         pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong3 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong4 & ::opacity(bA));
         // bottom
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong5 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong6 & ::opacity(bA));
         // right
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong7 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong8 & ::opacity(bA));*/

      // top1
      auto ppen1 = createø < ::draw2d::pen > ();
      ppen1->create_solid(1, colorStrong1.opaque());

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

      pdraw2dgraphicsImage1->set(ppen1);
      int margin = 10;
      int w = margin * 2;

      ::i32_point pointLast(margin, margin);
      ::i32_point pointNow;
      //pdraw2dgraphicsImage1->set_current_point(margin, margin);

      int imax = cx1 - margin;
      int jmax = cx1 / 2;
      int rmax = jmax * RAND_MAX;
      int rhalf = RAND_MAX / 2;
      int j = 0;
      int r1 = 0;
      int r2 = 0;
      int i;
      for(i = margin; i < jmax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pointNow.x=i;
         pointNow.y = r1 + r2 + margin + ((rand() - rhalf) * j * w / rmax);
         pdraw2dgraphicsImage1->line(pointLast, pointNow);
         pointLast = pointNow;
         j++;
      }
      for(; i < imax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pointNow.x = i;
         pointNow.y = r1 + r2 + margin + ((rand() - rhalf) * j * w / rmax);
         pdraw2dgraphicsImage1->line(pointLast, pointNow);
         pointLast = pointNow;
         j--;
      }

      pointLast.x =margin;
      pointLast.y =cy1-margin;
      //pdraw2dgraphicsImage1->set_current_point(margin, cy1 - margin);

      for(i = margin; i < jmax; i++)
      {
         pointNow.x = i;
         pointNow.y = cy1 - margin + ((rand() - rhalf) * j * w / rmax);
         pdraw2dgraphicsImage1->line(pointLast, pointNow);
         pointLast = pointNow;
         j++;
      }
      for(; i < imax; i++)
      {
         pointNow.x = i;
         pointNow.y = cy1 - margin + ((rand() - rhalf) * j * w / rmax);
         pdraw2dgraphicsImage1->line(pointLast, pointNow );
         pointLast = pointNow;
         j--;
      }

      pointLast.x = margin;
      pointLast.y = margin;
      //pdraw2dgraphicsImage1->set_current_point(margin, margin);

      // vertical
      imax = cy1 - margin;
      jmax = cy1 / 2;
      rmax = jmax * RAND_MAX;
      rhalf = RAND_MAX / 2;
      j = 0;
      r1 = 0;
      r2 = 0;
      for(i = margin; i < jmax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pointNow.x = r1 + r2 + margin + ((rand() - rhalf) * j * w / rmax);
         pointNow.y = i;
         pdraw2dgraphicsImage1->line(pointLast, pointNow);
         pointLast = pointNow;
         j++;
      }
      for(; i < imax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pointNow.x = r1 + r2 + margin + ((rand() - rhalf) * j * w / rmax);
         pointNow.y = i;
         pdraw2dgraphicsImage1->line(pointLast, pointNow);
         pointLast=pointNow;
         j--;
      }

      pointLast.x=cx1-margin;
      pointLast.y = margin;
      //pdraw2dgraphicsImage1->set_current_point(cx1 - margin, margin);

      for(i = margin; i < jmax; i++)
      {
         pointNow.x=cx1 - margin + ((rand() - rhalf) * j * w / rmax);
            pointNow.y=i;
         pdraw2dgraphicsImage1->line(pointLast, pointNow);
         pointLast=pointNow;
         j++;
      }
      for(; i < imax; i++)
      {
         pointNow.x=cx1 - margin + ((rand() - rhalf) * j * w / rmax);
         pointNow.y=i;
         pdraw2dgraphicsImage1->line(pointLast, pointNow);
         pointLast=pointNow;
         j--;
      }

      //pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 * 2 / 3, cx1 / 2, 1, , bA);
      //pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 * 2 / 3, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));

      {
         int x2 = cx1 / 2;
         int y2 = cy1 / 2;
         int w2 = cx1 / 2 - 1;
         int h2 = cy1 / 2 - 1;

         // top
         pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, w2, 1 }, colorStrong2 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ x2, 0, w2, 1 }, colorStrong2 & ::opacity(bA));
         // left
         pdraw2dgraphicsImage1->fill_rectangle({ 0,  0, 1, h2 }, colorStrong2 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ 0, y2, 1, h2 }, colorStrong2 & ::opacity(bA));
         // bottom
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, w2, 1 }, colorStrong2 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ x2, cy1 - 1, w2, 1 }, colorStrong2 & ::opacity(bA));
         // right
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, h2 }, colorStrong2 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, y2, 1, h2 }, colorStrong2 & ::opacity(bA));
      }

      /*   {
            ::draw2d::pen_pointer ppen1(get_app(), PS_SOLID, 0, colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush1(get_app(), colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen2(get_app(), PS_SOLID, 0, colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush2(get_app(), colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen3(get_app(), PS_SOLID, 0, colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush3(get_app(), colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen4(get_app(), PS_SOLID, 0, colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush4(get_app(), colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen5(get_app(), PS_SOLID, 0, colorStrong5.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush5(get_app(), colorStrong5.get_rgb() | (255 << 24));
            for(int i = 0; i < m_colortrack1a.get_size(); i++)
            {
               color_track1 & ct1 = m_colortrack1a[i];
               int x1 = ct1.m_pointColorTrack.x;
               int y1 = ct1.m_pointColorTrack.y;
               int d = ct1.m_dSize;
               switch(i % 5)
               {
               case 0:
                  {
                     pdraw2dgraphicsImage1->set(brush1);
                     pdraw2dgraphicsImage1->set(ppen1);
                  }
                  break;
               case 1:
                  {
                     pdraw2dgraphicsImage1->set(brush2);
                     pdraw2dgraphicsImage1->set(ppen2);
                  }
                  break;
               case 2:
                  {
                     pdraw2dgraphicsImage1->set(brush3);
                     pdraw2dgraphicsImage1->set(ppen3);
                  }
               case 3:
                  {
                     pdraw2dgraphicsImage1->set(brush4);
                     pdraw2dgraphicsImage1->set(ppen4);
                  }
               case 4:
                  {
                     pdraw2dgraphicsImage1->set(brush5);
                     pdraw2dgraphicsImage1->set(ppen5);
                  }
                  break;
               }
               pdraw2dgraphicsImage1->rectangle(x1, y1, x1 + d, y1 + d);
            }

         }*/



      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      ppixmapImage2->channel_multiply(10.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);
   }




   void visual_effect::RenderRain1(i32_rectangle_array & recta)
   {

      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);
      auto pimage4 = pgcom->get_image(e_image_temp4);
      auto pimageBuffer = pgcom->get_image(e_image_buffer);
      int cx1 = 0;
      int cy1 = 0;
      ::collection::index iReturnPoint = 0;

      {
      auto pdraw2dgraphicsImage4 = pimage4->acquire_graphics();

      if (ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimageFrame1 = pgcom->get_image(e_image_frame1);
         m_tool1.m_dMod = 4.2;
         m_tool1.m_dMinSize = 0;
         int cx1 = m_tool1.m_size.cx / 4;
         int cy1 = m_tool1.m_size.cy / 4;
         pimage1->create_as_descriptor({ cx1, cy1 }, m_pdraw2ddomain);
         pimage2->create_as_descriptor({ cx1, cy1 }, m_pdraw2ddomain);
         pimage3->create_as_descriptor({ cx1, cy1 }, m_pdraw2ddomain);
         pimage4->create_as_descriptor({ cx1, cy1 }, m_pdraw2ddomain);
         m_tool1.m_dAlpha = 0;
         auto ppixmapImageBack = pimageBack->map();
         m_water.create(cx1, cy1, ppixmapImageBack->color_indexes());
         pdraw2dgraphicsImage4->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimageFrame1);

            f64_rectangle rectangle(pimage4->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage4->draw(imagedrawing);

         }

         auto pdraw2dgraphicsImage3 = pimage3->acquire_graphics();

         pdraw2dgraphicsImage3->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimageBuffer);

            f64_rectangle rectangle(pimage3->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage3->draw(imagedrawing);

         }

      }
      cx1 = pimage1->width();
      cy1 = pimage1->height();



      //pdraw2dgraphicsImage4->BitBlt(0, 0, cx1, cy1, pdraw2dgraphicsImage3, 0, 0);


      iReturnPoint = ptransitioneffect->m_ptool001->m_iStepCount * 5 / 21;

      if (ptransitioneffect->m_ptool001->m_iStep >= iReturnPoint * 2)
      {

         ::image::image_source imagesource(pimage3);

         f64_rectangle rectangle(pimage1->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         imagedrawingoptions.opacity(10);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage4->draw(imagedrawing);

      }

   }
      auto ppixmapImage4=pimage4->map();
      auto ppixmapImage2=pimage2->map();
      ppixmapImage4->fill_channel(0, ::color::e_channel_opacity);
      ppixmapImage2->fill_channel(0, ::color::e_channel_opacity);

      //auto ppixmapImage4 = pimage4->map();

      //auto ppixmapImage2 = pimage2->map();

      m_water.to(ppixmapImage4->data(), ppixmapImage2->data());

      ppixmapImage4->fill_channel(255, ::color::e_channel_opacity);
      ppixmapImage2->fill_channel(255, ::color::e_channel_opacity);

      int mod = maximum(1, (int) m_tool1.m_dMod);
      if((m_tool1.m_iFrame % mod) == 0)
      {
         int x = rand() * cx1 / RAND_MAX;
         int y = rand() * cy1 / RAND_MAX;
         int r = (int) (rand() * minimum(m_tool1.m_dMinSize, 60.0) / RAND_MAX + minimum(m_tool1.m_dMinSize / 2, 60.0));
         int h = rand() * 100 / RAND_MAX;
         if(ptransitioneffect->m_ptool001->m_iStep < iReturnPoint)
         {
            m_tool1.m_dMinSize += 0.5;
         }
         else
         {
            m_tool1.m_dMinSize -= 0.5;
         }
         m_water.HeightBlob(x, y,
                            r, h, m_tool1.m_iPage);
      }

      if(m_tool1.m_dMinSize > 20 || m_tool1.m_dAlpha > 0)
         m_tool1.m_dAlpha += 0.5;
      if(ptransitioneffect->m_ptool001->m_iStep < iReturnPoint)
      {
         m_tool1.m_dMod -= 0.01;
         m_tool1.m_iFrame++;
      }
      else
      {
         m_tool1.m_dMod += 0.01;
         m_tool1.m_iFrame--;
      }
      m_tool1.m_iPage ^= 1;

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      //pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      pdraw2dgraphicsImageBack->stretch_image(pimage2, VISUAL_EFFECT_STRETCH_MODE);

      recta.add(m_tool1.m_rectangleX);

   }


   void visual_effect::RenderRotateEx5(i32_rectangle_array & recta)
   {

      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }

      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();
      
      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);
      auto pimage4 = pgcom->get_image(e_image_temp4);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         if(m_pointa.get_size() != cx1)
         {
            m_pointa.set_size(cx1);
            m_pointa1.set_size(cx1);
            m_pointa2.set_size(cx1);

            for(int i = 0; i < cx1; i++)
            {
               m_pointa[i].y = cy1 / 2;
               m_pointa1[i].y = 0;
               m_pointa1[i].y = 0;
            }
         }
      }

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage4->create_as_descriptor({m_tool1.m_size.cx, m_tool1.m_size.cy}, m_pdraw2ddomain);
      }

      if(m_iVisual == VisualEffectRotateEx6)
      {
         pimage2->clear_transparent();
         pimage3->clear_transparent();
      }

      StepGrow034(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      ::color::color colorStrong1 = m_color;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }

      auto ppen1 = createø < ::draw2d::pen > ();
      ppen1->create_solid(1, colorStrong1.opaque());
      auto ppenWhite = createø < ::draw2d::pen > ();
      ppenWhite->create_solid(3, argb(255, 205, 205, 205));
      int margin1 = cx1 / 8;
      int margin2 = cy1 / 2;
      int w = cy1 / 3;

      ::f64 jmul = (::f64) cy1 / (cx1 * 2.0);

      ::f64 delta = w;


      int imax = cx1 - margin1;
      int jmax = cx1 / 2;
      int rmax = jmax * RAND_MAX;
      ::f64 rhalf = RAND_MAX / 2.0;
      int j = 0;
//         int r1 = 0;
//         int r2 = 0;


      ::f64 offset;

      ::f64 jres;
      int i;
      for(i = margin1; i < jmax; i++)
      {
         /*if((i % 5) == 0)
         {
             r1 = (rand() - rhalf) * j * 1 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 2 / rmax;
         }*/
         m_pointa[i].x = i;
         //offset = r1 + r2 + ((rand() - rhalf) * j * delta / rmax);
         jres = j * jmul;
         offset = (rand() - rhalf) * j * delta / rmax;
         m_pointa[i].y = (int) maximum(margin2 - jres, minimum(margin2 + jres, m_pointa[i - 1].y + offset));
         m_pointa[i].y = (m_pointa[i].y + margin2) / 2;
         j++;
      }
      j = 0;
      for(i = imax - 1; i >= jmax; i--)
      {
         /*if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 1 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 2 / rmax;
         }*/
         m_pointa[i].x = i;
         //offset = r1 + r2 + ((rand() - rhalf) * j * delta / rmax);
         jres = j * jmul;
         offset = ((rand() - rhalf) * j * delta / rmax);
         m_pointa[i].y = (int) maximum(margin2 - jres, minimum(margin2 + jres, m_pointa[i + 1].y + offset));
         m_pointa[i].y = (m_pointa[i].y + margin2) / 2;
         j++;
      }

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();
      //bool bWhite;
      //bWhite = false;
      if(m_iVisual == VisualEffectRotateEx5)
      {
         pdraw2dgraphicsImage1->set(ppenWhite);
         for(i = margin1 + 1; i < imax; i++)
         {
            pdraw2dgraphicsImage1->line(m_pointa[i-1], m_pointa[i]);
         }
      }
      pdraw2dgraphicsImage1->set(ppen1);
      for(i = margin1+1; i < imax; i++)
      {
         pdraw2dgraphicsImage1->line(m_pointa[i-1], m_pointa[i]);
      }

      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1, cy1 }, argb(10, 0, 0, 0));

#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif


      if(m_iVisual == VisualEffectRotateEx6)
      {
         KEEP(pmain->get_user_interaction()->m_bTransferVoid);

         auto pdraw2dgraphicsImage4 = pimage4->acquire_graphics();

         pdraw2dgraphicsImage4->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimage1);

            f64_rectangle rectangle(pimage4->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage4->draw(imagedrawing);

         }

         pmain->get_user_interaction()->backimpact_feedback(pimage4);
         pdraw2dgraphicsImage1->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimage4);

            f64_rectangle rectangle(pimage1->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage1->draw(imagedrawing);

         }

      }



      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 0)
      {
         m_dAngleOffsetAddUp = (10.0 * rand() / RAND_MAX) - 5.0;
      }

      m_dAngleOffset = m_dAngleOffsetAddUp;
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

      ::f64 dAngleOffset = m_dAngleOffset;
      ::f64 dAngle;
      if(m_iGrowColor >= 0)
      {
         dAngle = 1.511 + dAngleOffset;
      }
      else
      {

         dAngle = -1.511 - dAngleOffset;
      }

      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->Rotate034(ppixmapImage1, dAngle, 0.95);

      ppixmapImage2->channel_multiply(127.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::RenderRotateEx7(i32_rectangle_array & recta)
   {

      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }



      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();
      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         if(m_pointa.get_size() != cx1)
         {
            m_pointa.set_size(cx1);
            m_pointa1.set_size(cx1);
            m_pointa2.set_size(cx1);

            for(int i = 0; i < cx1; i++)
            {
               m_pointa[i].y = cy1 / 2;
               m_pointa1[i].y = 0;
               m_pointa1[i].y = 0;
            }
         }
      }

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }


//         int s1 = rand() * 1 / RAND_MAX + 1;
//         int s2 = rand() * 1 / RAND_MAX + 1;
//         int s3 = rand() * 2 / RAND_MAX + 1;
//         int s4 = rand() * 2 / RAND_MAX + 1;

      ::i32_rectangle rcTrackBox;

      rcTrackBox.left   = 1;
      rcTrackBox.top    = 1;
      rcTrackBox.right  = cx1 - 1 - rcTrackBox.left;
      rcTrackBox.bottom = cy1 - 1 - rcTrackBox.top;

      ::i32_rectangle rcTrackBox2;

      rcTrackBox2.left   = 0;
      rcTrackBox2.top    = 0;
      rcTrackBox2.right  = cx1 - 1 - rcTrackBox2.left;
      rcTrackBox2.bottom = cy1 - 1 - rcTrackBox2.top;

      /*for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.Step();
         TrackDirection001(
            ct1.m_dDirection,
            ct1.m_dDirectionAddUp,
            ct1.m_rndgrowDirectionLatency);
         ct1.m_dCos = ::cos(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_dSin = ::sin(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_pointColorTrack.x += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dCos;
         ct1.m_pointColorTrack.y += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dSin;
         Constraint001(
            ct1.m_pointColorTrack,
            rcTrackBox,
            rcTrackBox2,
            ct1.m_dDirection);
         ct1.m_dSize = rand() * 5 / RAND_MAX + 1;
      }*/

      StepGrow034(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      /*StepGrow001(
         m_color2,
         m_iGrowColor2,
         m_iGrowMax2);

      StepGrow001(
         m_color3,
         m_iGrowColor3,
         m_iGrowMax3);

      StepGrow001(
         m_color4,
         m_iGrowColor4,
         m_iGrowMax4);*/

      ::color::color colorStrong1 = m_color;
      ::color::color colorStrong3 = m_color2;
      ::color::color colorStrong5 = m_color3;
      ::color::color colorStrong7 = m_color4;
      ::color::color colorStrong2;
      ::color::color colorStrong4;
      ::color::color colorStrong6;
      ::color::color colorStrong8;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.3;
         dS = 0.1;
         colorStrong2.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong3.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.9;
         colorStrong4.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong5.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong6.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong7.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong8.set_hls(dH, dL, dS);
      }

//
//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

//         ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      if(m_bGrowColor0)
      {
         //pdraw2dgraphicsImage1->fill_rectangle(0, 0, cx1, cy1, colorStrong1.get_rgb() | (255 << 24));
      }

      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
//         int c4 = rand() * 10 / RAND_MAX + 1;
















      /*   m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 1)
      {
         m_dAngleOffsetAddUp = (5.1 * rand() / RAND_MAX) - 2.05;
      }
      ::f64 dOffset3 = (1.0 * rand() / RAND_MAX) - .5;
      m_dAngleOffset += minimum(10.0, minimum(2.0, m_dAngleOffsetAddUp + dOffset3));
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

      ::f64 dAngleOffset = m_dAngleOffset;
      ::f64 dAngle;
      if(m_rndgrowAngleOffsetLatency.i > 50)
      {
         //dAngle = 10.111 + dAngleOffset;
         dAngle = m_dAngleOffset;
      }
      else
      {

         //dAngle = -10.111 - dAngleOffset;
         dAngle = -m_dAngleOffset;
      }
      pimage2->rotate(pimage1, dAngle, 0.95);*/
























      //pimage2->rotate(pimage1, dAngle, 1.009);
      //pimage2->Paste(pimage1);
      //pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4, m_color & ::opacity(bA));


      // top
      /*   pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong1 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
         // left
         pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong3 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong4 & ::opacity(bA));
         // bottom
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong5 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong6 & ::opacity(bA));
         // right
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong7 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong8 & ::opacity(bA));*/

      // top1

      /*
      auto ppen1 = createø < ::draw2d::pen > ();
      ppen1->create_solid(1, colorStrong1.get_rgb() | (255 << 24));
      auto ppenWhite = createø < ::draw2d::pen > ();
      ppenWhite->create_solid(3, argb(255, 205, 205, 205));
      int margin1 = 10;
         int margin2 = cy1 / 2;
      int w = cy1 / 3;

      int delta = 5;


      int imax = cx1 - margin1;
      int jmax = cx1 / 2;
      int rmax = jmax * RAND_MAX;
      int rhalf = RAND_MAX / 2;
      int j = 0;
      int r1 = 0;
      int r2 = 0;


      int offset;
      int i;
      for(i = margin1; i < jmax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 1 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 2 / rmax;
         }
         m_pointa[i].x = i;
         offset = r1 + r2 + ((rand() - rhalf) * j * delta / rmax);
         m_pointa[i].y = maximum(- j * w, minimum( j * w, m_pointa[i].y + offset));
         j++;
      }
      for(; i < imax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 1 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 2 / rmax;
         }
         m_pointa[i].x = i;
         offset = r1 + r2 + ((rand() - rhalf) * j * delta / rmax);
         m_pointa[i].y = maximum(- j * w, minimum( j * w, m_pointa[i].y + offset));
         j--;
      }
      pdraw2dgraphicsImage1->set(ppenWhite);
      pdraw2dgraphicsImage1->set_current_point(m_pointa[margin1].x, m_pointa[margin1].y);
      for(i = margin1; i < imax; i++)
      {
         pdraw2dgraphicsImage1->line_to(m_pointa[i].x, m_pointa[i].y);
      }
      pdraw2dgraphicsImage1->set(ppen1);
      pdraw2dgraphicsImage1->set_current_point(m_pointa[margin1].x, m_pointa[margin1].y);
      for(i = margin1; i < imax; i++)
      {
         pdraw2dgraphicsImage1->line_to(m_pointa[i].x, m_pointa[i].y);
      }

      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1, cy1, argb(255, 34, 34, 34), 10);

         pdraw2dgraphicsImage1->set_current_point(margin1, cy1 - margin2);

         for(i = margin1; i < jmax; i++)
         {
            pdraw2dgraphicsImage1->line_to(i, cy1 - margin2 + ((rand() - rhalf) * j * w / rmax));
            j++;
         }
         for(; i < imax; i++)
         {
            pdraw2dgraphicsImage1->line_to(i, cy1 - margin2 + ((rand() - rhalf) * j * w / rmax));
            j--;
         }

         pdraw2dgraphicsImage1->set_current_point(margin2, margin1);

         // vertical
         imax = cy1 - margin1;
         jmax = cy1 / 2;
         rmax = jmax * RAND_MAX;
         rhalf = RAND_MAX / 2;
         j = 0;
         r1 = 0;
         r2 = 0;
         for(i = margin1; i < jmax; i++)
         {
            if((i % 5) == 0)
            {
               r1 = (rand() - rhalf) * j * 3 / rmax;
            }
            if((i % 7) == 0)
            {
               r2 = (rand() - rhalf) * j * 5 / rmax;
            }
            pdraw2dgraphicsImage1->line_to(r1 + r2 + margin2 + ((rand() - rhalf) * j * w / rmax), i);
            j++;
         }
         for(; i < imax; i++)
         {
            if((i % 5) == 0)
            {
               r1 = (rand() - rhalf) * j * 3 / rmax;
            }
            if((i % 7) == 0)
            {
               r2 = (rand() - rhalf) * j * 5 / rmax;
            }
            pdraw2dgraphicsImage1->line_to(r1 + r2 + margin2 + ((rand() - rhalf) * j * w / rmax), i);
            j--;
         }

         pdraw2dgraphicsImage1->set_current_point(cx1 - margin2, margin1);

         for(i = margin1; i < jmax; i++)
         {
            pdraw2dgraphicsImage1->line_to(cx1 - margin2 + ((rand() - rhalf) * j * w / rmax), i);
            j++;
         }
         for(; i < imax; i++)
         {
            pdraw2dgraphicsImage1->line_to(cx1 - margin2 + ((rand() - rhalf) * j * w / rmax), i);
            j--;
         }*/

      //pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 * 2 / 3, cx1 / 2, 1, , bA);
      //pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 * 2 / 3, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));

      // top
      /* pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong2 & ::opacity(bA));
       pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
       // left
       pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong2 & ::opacity(bA));
       pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong2 & ::opacity(bA));
       // bottom
       pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong2 & ::opacity(bA));
       pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
       // right
       pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong2 & ::opacity(bA));
       pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong2 & ::opacity(bA));


      //   pdraw2dgraphicsImage1->fill_rectangle(0, 0, cx1 / 2, cy1 / 2, 0);*/
      /*   {
            ::draw2d::pen_pointer ppen1(get_app(), PS_SOLID, 0, colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush1(get_app(), colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen2(get_app(), PS_SOLID, 0, colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush2(get_app(), colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen3(get_app(), PS_SOLID, 0, colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush3(get_app(), colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen4(get_app(), PS_SOLID, 0, colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush4(get_app(), colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen5(get_app(), PS_SOLID, 0, colorStrong5.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush5(get_app(), colorStrong5.get_rgb() | (255 << 24));
            for(int i = 0; i < m_colortrack1a.get_size(); i++)
            {
               color_track1 & ct1 = m_colortrack1a[i];
               int x1 = ct1.m_pointColorTrack.x;
               int y1 = ct1.m_pointColorTrack.y;
               int d = ct1.m_dSize;
               switch(i % 5)
               {
               case 0:
                  {
                     pdraw2dgraphicsImage1->set(brush1);
                     pdraw2dgraphicsImage1->set(ppen1);
                  }
                  break;
               case 1:
                  {
                     pdraw2dgraphicsImage1->set(brush2);
                     pdraw2dgraphicsImage1->set(ppen2);
                  }
                  break;
               case 2:
                  {
                     pdraw2dgraphicsImage1->set(brush3);
                     pdraw2dgraphicsImage1->set(ppen3);
                  }
               case 3:
                  {
                     pdraw2dgraphicsImage1->set(brush4);
                     pdraw2dgraphicsImage1->set(ppen4);
                  }
               case 4:
                  {
                     pdraw2dgraphicsImage1->set(brush5);
                     pdraw2dgraphicsImage1->set(ppen5);
                  }
                  break;
               }
               pdraw2dgraphicsImage1->rectangle(x1, y1, x1 + d, y1 + d);
            }

         }*/

      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 0)
      {
         m_dAngleOffsetAddUp = (10.0 * rand() / RAND_MAX) - 5.0;
      }
      //m_dAngleOffset += m_dAngleOffsetAddUp;
      m_dAngleOffset = m_dAngleOffsetAddUp;
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

      ::f64 dAngleOffset = m_dAngleOffset;
      ::f64 dAngle;
      if(m_iGrowColor >= 0)
      {
         dAngle = 1.511 + dAngleOffset;
      }
      else
      {

         dAngle = -1.511 - dAngleOffset;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->Rotate034(ppixmapImage1, dAngle, 0.95);


      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      ppixmapImage2->channel_multiply(127.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);
   }





   void visual_effect::RenderAlphaPixelExplosion(i32_rectangle_array & recta)
   {
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();
      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);
      auto pimage4 = pgcom->get_image(e_image_temp4);
      auto pimageBuffer = pgcom->get_image(e_image_buffer);
      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimageFrame1 = pgcom->get_image(e_image_frame1);

         m_tool1.m_dMod = 4.2;
         m_tool1.m_dMinSize = 0;
         int cx1 = m_tool1.m_size.cx / 4;
         int cy1 = m_tool1.m_size.cy / 4;
         pimage1->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage4->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         m_tool1.m_dAlpha = 0;

         m_explosion.m_density = 1.5;
         m_explosion.m_minradius = 0.0;
         auto ppixmapImage1 = pimage1->map();
         m_explosion.create(cx1, cy1, ppixmapImage1->scan_size(), ppixmapImage1->color_indexes());
         m_explosion.Reset();

         auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

         pdraw2dgraphicsImage1->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimageFrame1);

            f64_rectangle rectangle(pimage1->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage1->draw(imagedrawing);

         }

         auto pdraw2dgraphicsImage3 = pimage3->acquire_graphics();

         pdraw2dgraphicsImage3->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);
         pdraw2dgraphicsImage3->clear(::color::transparent);
         auto pdraw2dgraphicsImage4 = pimage4->acquire_graphics();
         pdraw2dgraphicsImage4->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimageBuffer);

            f64_rectangle rectangle(pimage4->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage4->draw(imagedrawing);

         }


      }

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();



      ::collection::index iReturnPoint = ptransitioneffect->m_ptool001->m_iStepCount * 5 / 21;

      auto ppixmapImage4 = pimage4->map();

      auto ppixmapImage3 = pimage4->map();

      m_explosion.to(ppixmapImage4->data(), ppixmapImage3->data());

      /*int mod = maximum(1, (int) m_tool1.m_dMod);
      if((m_tool1.m_iFrame % mod) == 0)
      {
         int x = rand() * cx1 / RAND_MAX;
         int y = rand() * cy1 / RAND_MAX;
         int r = rand() * minimum(m_tool1.m_dMinSize, 60.0) / RAND_MAX + minimum(m_tool1.m_dMinSize / 2, 60.0);
         int h = rand() * 100 / RAND_MAX;
         if(ptransitioneffect->m_ptool001->m_iStep < iReturnPoint)
         {
            m_tool1.m_dMinSize += 0.5;
         }
         else
         {
            m_tool1.m_dMinSize -= 0.5;
         }
         m_water.HeightBlob(x, y,
                     r, h, m_tool1.m_iPage);
      }*/

      //m_explostion.CalcPixelExplosion(0, 0);


      if(m_tool1.m_dMinSize > 20 || m_tool1.m_dAlpha > 0)
         m_tool1.m_dAlpha += 0.5;
      if(ptransitioneffect->m_ptool001->m_iStep < iReturnPoint)
      {
         m_tool1.m_dMod -= 0.001;
         m_tool1.m_iFrame++;
      }
      else
      {
         m_tool1.m_dMod += 0.001;
         m_tool1.m_iFrame--;
      }
      m_tool1.m_iPage ^= 1;
      //pgraphicsBack->fill_rectangle(0, 0, cx, cy, argb(255, 0, 0, 0));
      //pgraphicsBack->fill_rectangle(100, 100, cx, cy, argb(255, 255, 255, 255));
      //pimageBack->stretch(::f64_rectangle(pimage3->size()), pimage2);

      //pimage2->channel_multiply(::color::e_channel_opacity, 50.0 / 255.0);

      {

         auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

         ::image::image_source imagesource(pimage3);

         f64_rectangle rectangle(::i64_size(cx1, cy1));

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         imagedrawingoptions.opacity(25);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(m_tool1.m_rectangleX);

   }


   void visual_effect::RenderPixelExplosion(i32_rectangle_array & recta)
   {
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();
      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);
      auto pimage4 = pgcom->get_image(e_image_temp4);
      auto pimageBuffer = pgcom->get_image(e_image_buffer);
      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
//            auto pimageFrame1 = pgcom->get_image(e_image_frame1);

         m_tool1.m_dMod = 4.2;
         m_tool1.m_dMinSize = 0;
         int cx1 = m_tool1.m_size.cx / 4;
         int cy1 = m_tool1.m_size.cy / 4;
         pimage1->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage4->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         m_tool1.m_dAlpha = 0;

         m_explosion.m_density = 1.5;
         m_explosion.m_minradius = 0.0;
         auto ppixmapImage1 = pimage1->map();
         m_explosion.create(cx1, cy1, ppixmapImage1->scan_size(), ppixmapImage1->color_indexes());
         m_explosion.Reset();

         auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

         pdraw2dgraphicsImage1->fill_rectangle(::f64_rectangle_dimension(0, 0, cx1, cy1), argb(0, 0, 0, 0));

         auto pdraw2dgraphicsImage3 = pimage3->acquire_graphics();

         pdraw2dgraphicsImage3->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimageBuffer);

            f64_rectangle rectangle(pimage3->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage3->draw(imagedrawing);

         }


      }

      {

         ::image::image_source imagesource(pimage3);

         f64_rectangle rectangle(pimage1->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         auto pdraw2dgraphicsImage4 = pimage4->acquire_graphics();

         pdraw2dgraphicsImage4->draw(imagedrawing);


      }

      ::image::image_source imagesource(pimage1);

      f64_rectangle rectangle(pimage1->size());

      ::image::image_drawing_options imagedrawingoptions(rectangle);

      imagedrawingoptions.opacity(maximum(minimum(255, m_tool1.m_dAlpha), 0));

      ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);
      
      //imagedrawing.set(, pimage1);



//      pdraw2dgraphicsImage4->draw(imagedrawing);
//      psystem->imaging().bitmap_blend(
//      pdraw2dgraphicsImage4,
//      ::i32_point(), ,
//      pdraw2dgraphicsImage1,
//      ::i32_point(),
//      (::u8) );

      ::collection::index iReturnPoint = ptransitioneffect->m_ptool001->m_iStepCount * 5 / 21;

      auto ppixmapImage4 = pimage4->map();

      auto ppixmapImage2 = pimage2->map();

      m_explosion.to(ppixmapImage4->data(), ppixmapImage2->data());

      /*int mod = maximum(1, (int) m_tool1.m_dMod);
      if((m_tool1.m_iFrame % mod) == 0)
      {
         int x = rand() * cx1 / RAND_MAX;
         int y = rand() * cy1 / RAND_MAX;
         int r = rand() * minimum(m_tool1.m_dMinSize, 60.0) / RAND_MAX + minimum(m_tool1.m_dMinSize / 2, 60.0);
         int h = rand() * 100 / RAND_MAX;
         if(ptransitioneffect->m_ptool001->m_iStep < iReturnPoint)
         {
            m_tool1.m_dMinSize += 0.5;
         }
         else
         {
            m_tool1.m_dMinSize -= 0.5;
         }
         m_water.HeightBlob(x, y,
                     r, h, m_tool1.m_iPage);
      }*/

      //   CalcPixelExplosion(0, 0);


      if(m_tool1.m_dMinSize > 20 || m_tool1.m_dAlpha > 0)
         m_tool1.m_dAlpha += 0.5;
      if(ptransitioneffect->m_ptool001->m_iStep < iReturnPoint)
      {
         m_tool1.m_dMod -= 0.01;
         m_tool1.m_iFrame++;
      }
      else
      {
         m_tool1.m_dMod += 0.01;
         m_tool1.m_iFrame--;
      }
      m_tool1.m_iPage ^= 1;
      //pgraphicsBack->fill_rectangle(0, 0, cx, cy, argb(255, 0, 0, 0));
      //pgraphicsBack->fill_rectangle(100, 100, cx, cy, argb(255, 255, 255, 255));

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage2);

         f64_rectangle rectangle(pimage3->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(m_tool1.m_rectangleX);

   }


   void visual_effect::RenderPixelExplosion2(i32_rectangle_array & recta)
   {

      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();
      gcom * pgcom = pmain->get_gcom();

      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBuffer = pgcom->get_image(e_image_buffer);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);
      auto pimage4 = pgcom->get_image(e_image_temp4);
      //auto pimageBuffer = pgcom->get_image(e_image_buffer);
      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimageFrame1 = pgcom->get_image(e_image_frame1);

         m_tool1.m_dMod = 4.2;
         m_tool1.m_dMinSize = 0;
         int cx1 = m_tool1.m_size.cx / 4;
         int cy1 = m_tool1.m_size.cy / 4;
         pimage1->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage4->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         m_tool1.m_dAlpha = 0;

         m_explosion.m_density = 1.8;
         m_explosion.m_minradius = 1.7;
         auto ppixmapImage1 = pimage1->map();
         m_explosion.create(cx1, cy1, ppixmapImage1->scan_size(), ppixmapImage1->color_indexes());
         m_explosion.Reset();

         auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

         pdraw2dgraphicsImage1->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimageBuffer);

            f64_rectangle rectangle(pimage1->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage1->draw(imagedrawing);

         }

         auto pdraw2dgraphicsImage3 = pimage3->acquire_graphics();

         pdraw2dgraphicsImage3->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimageFrame1);

            f64_rectangle rectangle(pimage3->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage3->draw(imagedrawing);

         }

      }

      //int cx1 = pimage1->width();
      //int cy1 = pimage1->height();

      auto ppixmaoImage3 = pimage3->map();

      ppixmaoImage3->clear(::color::transparent);

      {

         auto pdraw2dgraphicsImage4 = pimage1->acquire_graphics();

         ::image::image_source imagesource(pimageBuffer);

         f64_rectangle rectangle(pimage4->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage4->draw(imagedrawing);

      }

#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      /*psystem->imaging().bitmap_blend(
         pdraw2dgraphicsImage4,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage1,
         0, 0,
         (::u8) maximum(minimum(255, m_tool1.m_dAlpha), 0));*/

      ::collection::index iReturnPoint = ptransitioneffect->m_ptool001->m_iStepCount * 5 / 21;

      auto ppixmapImage4 = pimage4->map();

      auto ppixmapImage3 = pimage3->map();

      m_explosion.to(ppixmapImage4->data(), ppixmapImage3->data());

      /*int mod = maximum(1, (int) m_tool1.m_dMod);
      if((m_tool1.m_iFrame % mod) == 0)
      {
         int x = rand() * cx1 / RAND_MAX;
         int y = rand() * cy1 / RAND_MAX;
         int r = rand() * minimum(m_tool1.m_dMinSize, 60.0) / RAND_MAX + minimum(m_tool1.m_dMinSize / 2, 60.0);
         int h = rand() * 100 / RAND_MAX;
         if(ptransitioneffect->m_ptool001->m_iStep < iReturnPoint)
         {
            m_tool1.m_dMinSize += 0.5;
         }
         else
         {
            m_tool1.m_dMinSize -= 0.5;
         }
         m_water.HeightBlob(x, y,
                     r, h, m_tool1.m_iPage);
      }*/

      //m_explostion.CalcPixelExplosion(0, 0);


      if(m_tool1.m_dMinSize > 20 || m_tool1.m_dAlpha > 0)
         m_tool1.m_dAlpha += 0.5;
      if(ptransitioneffect->m_ptool001->m_iStep < iReturnPoint)
      {
         m_tool1.m_dMod -= 0.01;
         m_tool1.m_iFrame++;
      }
      else
      {
         m_tool1.m_dMod += 0.01;
         m_tool1.m_iFrame--;
      }
      m_tool1.m_iPage ^= 1;

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage3);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(m_tool1.m_rectangleX);

   }


   void visual_effect::RenderRotateEx8(i32_rectangle_array & recta)
   {
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }



      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage2->acquire_graphics()->clear(::color::transparent);
         pimage3->acquire_graphics()->clear(::color::transparent);
      }

//      int iRand123 = rand();
//         int s1 = rand() * 1 / RAND_MAX + 1;
//         int s2 = rand() * 1 / RAND_MAX + 1;
//         int s3 = rand() * 2 / RAND_MAX + 1;
//         int s4 = rand() * 2 / RAND_MAX + 1;

      ::i32_rectangle rcTrackBox;

      rcTrackBox.left   = 1;
      rcTrackBox.top    = 1;
      rcTrackBox.right  = cx1 - 1 - rcTrackBox.left;
      rcTrackBox.bottom = cy1 - 1 - rcTrackBox.top;

      ::i32_rectangle rcTrackBox2;

      rcTrackBox2.left   = 0;
      rcTrackBox2.top    = 0;
      rcTrackBox2.right  = cx1 - 1 - rcTrackBox2.left;
      rcTrackBox2.bottom = cy1 - 1 - rcTrackBox2.top;

      /*for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.Step();
         TrackDirection001(
            ct1.m_dDirection,
            ct1.m_dDirectionAddUp,
            ct1.m_rndgrowDirectionLatency);
         ct1.m_dCos = ::cos(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_dSin = ::sin(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_pointColorTrack.x += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dCos;
         ct1.m_pointColorTrack.y += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dSin;
         Constraint001(
            ct1.m_pointColorTrack,
            rcTrackBox,
            rcTrackBox2,
            ct1.m_dDirection);
         ct1.m_dSize = rand() * 5 / RAND_MAX + 1;
      }*/

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      StepGrow001(
      m_color2,
      m_iGrowColor2,
      m_iGrowMax2);

      StepGrow001(
      m_color3,
      m_iGrowColor3,
      m_iGrowMax3);

      StepGrow001(
      m_color4,
      m_iGrowColor4,
      m_iGrowMax4);

      ::color::color colorStrong1 = m_color;
      ::color::color colorStrong3 = m_color2;
      ::color::color colorStrong5 = m_color3;
      ::color::color colorStrong7 = m_color4;
      ::color::color colorStrong2;
      ::color::color colorStrong4;
      ::color::color colorStrong6;
      ::color::color colorStrong8;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.3;
         dS = 0.1;
         colorStrong2.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong3.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.9;
         colorStrong4.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong5.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong6.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong7.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong8.set_hls(dH, dL, dS);
      }


//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

//         ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      if(m_bGrowColor0)
      {
         //pdraw2dgraphicsImage1->fill_rectangle(0, 0, cx1, cy1, colorStrong1.get_rgb() | (255 << 24));
      }

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
//         int c4 = rand() * 10 / RAND_MAX + 1;


      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 1)
      {
         m_dAngleOffsetAddUp = (5.1 * rand() / RAND_MAX) - 2.05;
      }
      ::f64 dOffset3 = (1.0 * rand() / RAND_MAX) - .5;
      m_dAngleOffset += minimum(10.0, minimum(2.0, m_dAngleOffsetAddUp + dOffset3));
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

//         ::f64 dAngleOffset = m_dAngleOffset;
      ::f64 dAngle;
      if(m_rndgrowAngleOffsetLatency.i > 50)
      {
         //dAngle = 10.111 + dAngleOffset;
         dAngle = m_dAngleOffset;
      }
      else
      {

         //dAngle = -10.111 - dAngleOffset;
         dAngle = -m_dAngleOffset;
      }
      auto ppixmapImage2=pimage2->map();
      auto ppixmapImage1=pimage1->map();
      ppixmapImage2->Rotate034(ppixmapImage1, dAngle, 1.09);
      //pimage2->rotate(pimage1, dAngle, 1.009);
      //pimage2->Paste(pimage1);
      //pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4, m_color & ::opacity(bA));


      // top
      /*   pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong1 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
         // left
         pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong3 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong4 & ::opacity(bA));
         // bottom
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong5 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong6 & ::opacity(bA));
         // right
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong7 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong8 & ::opacity(bA));*/

      // top1
      auto ppen1 = createø < ::draw2d::pen > ();
      ppen1->create_solid(1, colorStrong1.opaque());

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();
      pdraw2dgraphicsImage1->set(ppen1);
      int marginx = cx1 / 12;
      int marginy = cy1 * 5 / 11;
      int w = marginx * 2;
      ::i32_point pointLast (marginx, marginy);
      //pdraw2dgraphicsImage1->set_current_point(marginx, marginy);

      int imax = cx1 - marginx;
      int jmax = cx1 / 2;
      int rmax = jmax * RAND_MAX;
      int rhalf = RAND_MAX / 2;
      int j = 0;
      int r1 = 0;
      int r2 = 0;
      int i;
      for(i = marginx; i < jmax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(i, r1 + r2 + marginy + ((rand() - rhalf) * j * w / rmax)));
         j++;
      }
      for(; i < imax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(i, r1 + r2 + marginy + ((rand() - rhalf) * j * w / rmax)));
         j--;
      }

      //pdraw2dgraphicsImage1->set_current_point(marginx, cy1 - marginy);
      pointLast.x= marginx;
      pointLast.y = cy1-marginy;

      for(i = marginx; i < jmax; i++)
      {
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(i, cy1 - marginy + ((rand() - rhalf) * j * w / rmax)));
         j++;
      }
      for(; i < imax; i++)
      {
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(i, cy1 - marginy + ((rand() - rhalf) * j * w / rmax)));
         j--;
      }

      //pdraw2dgraphicsImage1->set_current_point(marginx, marginy);
      pointLast.x=marginx;
      pointLast.y =marginy;

      // vertical
      //   imax = cy1 - margin;
      jmax = cy1 / 2;
      rmax = jmax * RAND_MAX;
      rhalf = RAND_MAX / 2;
      j = 0;
      r1 = 0;
      r2 = 0;
      /* for(i = margin; i < jmax; i++)
       {
          if((i % 5) == 0)
          {
             r1 = (rand() - rhalf) * j * 3 / rmax;
          }
          if((i % 7) == 0)
          {
             r2 = (rand() - rhalf) * j * 5 / rmax;
          }
          pdraw2dgraphicsImage1->line_to(r1 + r2 + marginy + ((rand() - rhalf) * j * w / rmax), i);
          j++;
       }
       for(; i < imax; i++)
       {
          if((i % 5) == 0)
          {
             r1 = (rand() - rhalf) * j * 3 / rmax;
          }
          if((i % 7) == 0)
          {
             r2 = (rand() - rhalf) * j * 5 / rmax;
          }
          pdraw2dgraphicsImage1->line_to(r1 + r2 + marginy + ((rand() - rhalf) * j * w / rmax), i);
          j--;
       }*/

      /*
         pdraw2dgraphicsImage1->set_current_point(cx1 - margin, margin);

         for(i = margin; i < jmax; i++)
         {
            pdraw2dgraphicsImage1->line_to(cx1 - margin + ((rand() - rhalf) * j * w / rmax), i);
            j++;
         }
         for(; i < imax; i++)
         {
            pdraw2dgraphicsImage1->line_to(cx1 - margin + ((rand() - rhalf) * j * w / rmax), i);
            j--;
         }*/

      //pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 * 2 / 3, cx1 / 2, 1, , bA);
      //pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 * 2 / 3, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));

      // top
      /*pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong2 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
      // left
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong2 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong2 & ::opacity(bA));
      // bottom
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong2 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
      // right
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong2 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong2 & ::opacity(bA));*/

      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1, cy1 }, argb(10, 0, 0, 0));

      /*   {
            ::draw2d::pen_pointer ppen1(get_app(), PS_SOLID, 0, colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush1(get_app(), colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen2(get_app(), PS_SOLID, 0, colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush2(get_app(), colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen3(get_app(), PS_SOLID, 0, colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush3(get_app(), colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen4(get_app(), PS_SOLID, 0, colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush4(get_app(), colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen5(get_app(), PS_SOLID, 0, colorStrong5.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush5(get_app(), colorStrong5.get_rgb() | (255 << 24));
            for(int i = 0; i < m_colortrack1a.get_size(); i++)
            {
               color_track1 & ct1 = m_colortrack1a[i];
               int x1 = ct1.m_pointColorTrack.x;
               int y1 = ct1.m_pointColorTrack.y;
               int d = ct1.m_dSize;
               switch(i % 5)
               {
               case 0:
                  {
                     pdraw2dgraphicsImage1->set(brush1);
                     pdraw2dgraphicsImage1->set(ppen1);
                  }
                  break;
               case 1:
                  {
                     pdraw2dgraphicsImage1->set(brush2);
                     pdraw2dgraphicsImage1->set(ppen2);
                  }
                  break;
               case 2:
                  {
                     pdraw2dgraphicsImage1->set(brush3);
                     pdraw2dgraphicsImage1->set(ppen3);
                  }
               case 3:
                  {
                     pdraw2dgraphicsImage1->set(brush4);
                     pdraw2dgraphicsImage1->set(ppen4);
                  }
               case 4:
                  {
                     pdraw2dgraphicsImage1->set(brush5);
                     pdraw2dgraphicsImage1->set(ppen5);
                  }
                  break;
               }
               pdraw2dgraphicsImage1->rectangle(x1, y1, x1 + d, y1 + d);
            }

         }*/



      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      //auto ppixmapImage2 = pimage2->map();

      ppixmapImage2->channel_multiply(127.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }


      // call ipp here
      //pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      //pimageBack->stretch(::f64_rectangle(pimageBack->size()), pimage1);

      m_presizer->do_resize(pimageBack, pimage1);

      recta.add(rectangleX);

   }


   void visual_effect::RenderExpand4(i32_rectangle_array & recta)
   {
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }



      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }


      ::i32_rectangle rcTrackBox;

      rcTrackBox.left   = 1;
      rcTrackBox.top    = 1;
      rcTrackBox.right  = cx1 - 1 - rcTrackBox.left;
      rcTrackBox.bottom = cy1 - 1 - rcTrackBox.top;

      ::i32_rectangle rcTrackBox2;

      rcTrackBox2.left   = 0;
      rcTrackBox2.top    = 0;
      rcTrackBox2.right  = cx1 - 1 - rcTrackBox2.left;
      rcTrackBox2.bottom = cy1 - 1 - rcTrackBox2.top;

      /*for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.Step();
         TrackDirection001(
            ct1.m_dDirection,
            ct1.m_dDirectionAddUp,
            ct1.m_rndgrowDirectionLatency);
         ct1.m_dCos = ::cos(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_dSin = ::sin(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_pointColorTrack.x += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dCos;
         ct1.m_pointColorTrack.y += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dSin;
         Constraint001(
            ct1.m_pointColorTrack,
            rcTrackBox,
            rcTrackBox2,
            ct1.m_dDirection);
         ct1.m_dSize = rand() * 5 / RAND_MAX + 1;
      }*/

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      StepGrow001(
      m_color2,
      m_iGrowColor2,
      m_iGrowMax2);

      StepGrow001(
      m_color3,
      m_iGrowColor3,
      m_iGrowMax3);

      StepGrow001(
      m_color4,
      m_iGrowColor4,
      m_iGrowMax4);

      ::color::color colorStrong1 = m_color;
      ::color::color colorStrong3 = m_color2;
      ::color::color colorStrong5 = m_color3;
      ::color::color colorStrong7 = m_color4;
      ::color::color colorStrong2;
      ::color::color colorStrong4;
      ::color::color colorStrong6;
      ::color::color colorStrong8;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.3;
         dS = 0.1;
         colorStrong2.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong3.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.9;
         colorStrong4.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong5.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong6.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong7.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong8.set_hls(dH, dL, dS);
      }


//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

      ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      if(m_bGrowColor0)
      {
         //pdraw2dgraphicsImage1->fill_rectangle(0, 0, cx1, cy1, colorStrong1.get_rgb() | (255 << 24));
      }

      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
//         int c4 = rand() * 10 / RAND_MAX + 1;


      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 1)
      {
         m_dAngleOffsetAddUp = (5.1 * rand() / RAND_MAX) - 2.05;
      }
      ::f64 dOffset3 = (1.0 * rand() / RAND_MAX) - .5;
      m_dAngleOffset += minimum(10.0, minimum(2.0, m_dAngleOffsetAddUp + dOffset3));
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

//         ::f64 dAngleOffset = m_dAngleOffset;
      //::f64 dAngle;
      //if(m_rndgrowAngleOffsetLatency.i > 50)
      //{
      //   //dAngle = 10.111 + dAngleOffset;
      //   dAngle = m_dAngleOffset;
      //}
      //else
      //{

      //   //dAngle = -10.111 - dAngleOffset;
      //   dAngle = -m_dAngleOffset;
      //}
      //pimage2->rotate(pimage1, dAngle, 1.09);
      //pimage2->rotate(pimage1, dAngle, 1.009);
      //pimage2->Paste(pimage1);
      //pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4, m_color & ::opacity(bA));


      // top
      /*   pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong1 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
         // left
         pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong3 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong4 & ::opacity(bA));
         // bottom
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong5 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong6 & ::opacity(bA));
         // right
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong7 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong8 & ::opacity(bA));*/

      // top1
      auto ppen1 = createø < ::draw2d::pen > ();
      ppen1->create_solid(1, colorStrong1.opaque());
      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();
      pdraw2dgraphicsImage1->set(ppen1);
      int margin = 10;
      int w = margin * 2;
      ::i32_point pointLast;
      pointLast.x=margin;
      pointLast.y=margin;
      //pdraw2dgraphicsImage1->set_current_point(margin, margin);

      int imax = cx1 - margin;
      int jmax = cx1 / 2;
      int rmax = jmax * RAND_MAX;
      int rhalf = RAND_MAX / 2;
      int j = 0;
      int r1 = 0;
      int r2 = 0;
      int i;
      for(i = margin; i < jmax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(i, r1 + r2 + margin + ((rand() - rhalf) * j * w / rmax)));
         j++;
      }
      for(; i < imax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(i, r1 + r2 + margin + ((rand() - rhalf) * j * w / rmax)));
         j--;
      }

      pointLast.x=margin;
      pointLast.y = cy1-margin;
      //pdraw2dgraphicsImage1->set_current_point(margin, cy1 - margin);

      for(i = margin; i < jmax; i++)
      {
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(i, cy1 - margin + ((rand() - rhalf) * j * w / rmax)));
         j++;
      }
      for(; i < imax; i++)
      {
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(i, cy1 - margin + ((rand() - rhalf) * j * w / rmax)));
         j--;
      }

      pointLast.x=margin;
      pointLast.y=margin;
      //pdraw2dgraphicsImage1->set_current_point(margin, margin);

      // vertical
      imax = cy1 - margin;
      jmax = cy1 / 2;
      rmax = jmax * RAND_MAX;
      rhalf = RAND_MAX / 2;
      j = 0;
      r1 = 0;
      r2 = 0;
      for(i = margin; i < jmax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(r1 + r2 + margin + ((rand() - rhalf) * j * w / rmax), i));
         j++;
      }
      for(; i < imax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(r1 + r2 + margin + ((rand() - rhalf) * j * w / rmax), i));
         j--;
      }

      pointLast.x = cx1-margin;
      pointLast.y =margin;
      //pdraw2dgraphicsImage1->set_current_point(cx1 - margin, margin);

      for(i = margin; i < jmax; i++)
      {
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(cx1 - margin + ((rand() - rhalf) * j * w / rmax), i));
         j++;
      }
      for(; i < imax; i++)
      {
         pdraw2dgraphicsImage1->process_line(pointLast, ::i32_point(cx1 - margin + ((rand() - rhalf) * j * w / rmax), i));
         j--;
      }

      //pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 * 2 / 3, cx1 / 2, 1, , bA);
      //pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 * 2 / 3, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));

      {
         int x2 = cx1 / 2;
         int y2 = cy1 / 2;
         int w2 = cx1 / 2 - 1;
         int h2 = cy1 / 2 - 1;

         // top
         pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, w2, 1 } , colorStrong2 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ x2, 0, w2, 1 }, colorStrong2 & ::opacity(bA));
         // left
         pdraw2dgraphicsImage1->fill_rectangle({ 0,  0, 1, h2 }, colorStrong2 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ 0, y2, 1, h2 }, colorStrong2 & ::opacity(bA));
         // bottom
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, w2, 1 }, colorStrong2 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ x2, cy1 - 1, w2, 1 }, colorStrong2 & ::opacity(bA));
         // right
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, h2 }, colorStrong2 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, y2, 1, h2 }, colorStrong2 & ::opacity(bA));
      }

      /*   {
            ::draw2d::pen_pointer ppen1(get_app(), PS_SOLID, 0, colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush1(get_app(), colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen2(get_app(), PS_SOLID, 0, colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush2(get_app(), colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen3(get_app(), PS_SOLID, 0, colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush3(get_app(), colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen4(get_app(), PS_SOLID, 0, colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush4(get_app(), colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen5(get_app(), PS_SOLID, 0, colorStrong5.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush5(get_app(), colorStrong5.get_rgb() | (255 << 24));
            for(int i = 0; i < m_colortrack1a.get_size(); i++)
            {
               color_track1 & ct1 = m_colortrack1a[i];
               int x1 = ct1.m_pointColorTrack.x;
               int y1 = ct1.m_pointColorTrack.y;
               int d = ct1.m_dSize;
               switch(i % 5)
               {
               case 0:
                  {
                     pdraw2dgraphicsImage1->set(brush1);
                     pdraw2dgraphicsImage1->set(ppen1);
                  }
                  break;
               case 1:
                  {
                     pdraw2dgraphicsImage1->set(brush2);
                     pdraw2dgraphicsImage1->set(ppen2);
                  }
                  break;
               case 2:
                  {
                     pdraw2dgraphicsImage1->set(brush3);
                     pdraw2dgraphicsImage1->set(ppen3);
                  }
               case 3:
                  {
                     pdraw2dgraphicsImage1->set(brush4);
                     pdraw2dgraphicsImage1->set(ppen4);
                  }
               case 4:
                  {
                     pdraw2dgraphicsImage1->set(brush5);
                     pdraw2dgraphicsImage1->set(ppen5);
                  }
                  break;
               }
               pdraw2dgraphicsImage1->rectangle(x1, y1, x1 + d, y1 + d);
            }

         }*/



      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      auto ppixmapImage2 = pimage2->map();

      ppixmapImage2->channel_multiply(127.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);


      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::RenderExpand5(i32_rectangle_array & recta)
   {
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }

      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);
      auto pimage4 = pgcom->get_image(e_image_temp4);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         if(m_pointa.get_size() != cx1)
         {
            m_pointa.set_size(cx1);
            m_pointa1.set_size(cx1);
            m_pointa2.set_size(cx1);

            for(int i = 0; i < cx1; i++)
            {
               m_pointa[i].y = cy1 / 2;
               m_pointa1[i].y = 0;
               m_pointa1[i].y = 0;
            }
         }
      }

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage4->create_as_descriptor({m_tool1.m_size.cx, m_tool1.m_size.cy}, m_pdraw2ddomain);
      }

      if(m_iVisual == VisualEffectExpand6)
      {
         pimage2->clear_transparent();
         pimage3->clear_transparent();
      }

      StepGrow034(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      ::color::color colorStrong1 = m_color;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }

      auto ppen1 = createø < ::draw2d::pen > ();
      ppen1->create_solid(1, colorStrong1.opaque());
      auto ppenWhite = createø < ::draw2d::pen > ();
      ppenWhite->create_solid(3, argb(255, 205, 205, 205));
      int margin1 = cx1 / 8;
      int margin2 = cy1 / 2;
      int w = cy1 / 3;

      ::f64 jmul = (::f64) cy1 / (cx1 * 2.0);

      ::f64 delta = w;


      int imax = cx1 - margin1;
      int jmax = cx1 / 2;
      int rmax = jmax * RAND_MAX;
      ::f64 rhalf = RAND_MAX / 2.0;
      int j = 0;
//         int r1 = 0;
//         int r2 = 0;


      ::f64 offset;

      ::f64 jres;
      int i;
      for(i = margin1; i < jmax; i++)
      {
         /*if((i % 5) == 0)
         {
             r1 = (rand() - rhalf) * j * 1 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 2 / rmax;
         }*/
         m_pointa[i].x = i;
         //offset = r1 + r2 + ((rand() - rhalf) * j * delta / rmax);
         jres = j * jmul;
         offset = (rand() - rhalf) * j * delta / rmax;
         m_pointa[i].y = (int) maximum(margin2 - jres, minimum(margin2 + jres, m_pointa[i - 1].y + offset));
         m_pointa[i].y = (int) (m_pointa[i].y + margin2) / 2;
         j++;
      }
      j = 0;
      for(i = imax - 1; i >= jmax; i--)
      {
         /*if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 1 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 2 / rmax;
         }*/
         m_pointa[i].x = i;
         //offset = r1 + r2 + ((rand() - rhalf) * j * delta / rmax);
         jres = j * jmul;
         offset = ((rand() - rhalf) * j * delta / rmax);
         m_pointa[i].y = (int) maximum(margin2 - jres, minimum(margin2 + jres, m_pointa[i + 1].y + offset));
         m_pointa[i].y = (int) (m_pointa[i].y + margin2) / 2;
         j++;
      }

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();
      //bool bWhite;
      //bWhite = false;
      if(m_iVisual == VisualEffectRotateEx5)
      {
         pdraw2dgraphicsImage1->set(ppenWhite);
//         pdraw2dgraphicsImage1->set_current_point(m_pointa[margin1].x, m_pointa[margin1].y);
         //for(i = margin1+1; i < imax; i++)
         //{
            pdraw2dgraphicsImage1->polyline(&m_pointa[margin1], imax-margin1-1);
         //}
      }
      pdraw2dgraphicsImage1->set(ppen1);
      //pdraw2dgraphicsImage1->set_current_point(m_pointa[margin1].x, m_pointa[margin1].y);
      //for(i = margin1; i < imax; i++)
      //{
         pdraw2dgraphicsImage1->polyline(&m_pointa[margin1], imax-margin1-1);
      //}

      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1, cy1 }, argb(10, 0, 0, 0));

#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      if(m_iVisual == VisualEffectRotateEx6)
      {

         KEEP(pmain->get_user_interaction()->m_bTransferVoid);

         {

            auto pdraw2dgraphicsImage4 = pimage1->acquire_graphics();

            ::image::image_source imagesource(pimage1);

            f64_rectangle rectangle(pimage4->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage4->draw(imagedrawing);

         }

         pmain->get_user_interaction()->backimpact_feedback(pimage4);

         pdraw2dgraphicsImage1->set_interpolation_mode(::draw2d::e_interpolation_mode_high_quality_bicubic);

         {

            ::image::image_source imagesource(pimage4);

            f64_rectangle rectangle(pimage1->size());

            ::image::image_drawing_options imagedrawingoptions(rectangle);

            ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

            pdraw2dgraphicsImage1->draw(imagedrawing);

         }

      }



      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 0)
      {
         m_dAngleOffsetAddUp = (10.0 * rand() / RAND_MAX) - 5.0;
      }

      m_dAngleOffset = m_dAngleOffsetAddUp;
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

      //::f64 dAngleOffset = m_dAngleOffset;
      //::f64 dAngle;
      //if(m_iGrowColor >= 0)
      //{
      //   dAngle = 1.511 + dAngleOffset;
      //}
      //else
      //{

      //   dAngle = -1.511 - dAngleOffset;
      //}
      //pimage2->Rotate034(pimage1, dAngle, 0.95);

      auto ppixmapImage2 = pimage2->map();

      ppixmapImage2->channel_multiply(127.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


   void visual_effect::RenderExpand7(i32_rectangle_array & recta)
   {
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }



      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

      //auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         if(m_pointa.get_size() != cx1)
         {
            m_pointa.set_size(cx1);
            m_pointa1.set_size(cx1);
            m_pointa2.set_size(cx1);

            for(int i = 0; i < cx1; i++)
            {
               m_pointa[i].y = cy1 / 2;
               m_pointa1[i].y = 0;
               m_pointa1[i].y = 0;
            }
         }
      }

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }


//         int s1 = rand() * 1 / RAND_MAX + 1;
//         int s2 = rand() * 1 / RAND_MAX + 1;
//         int s3 = rand() * 2 / RAND_MAX + 1;
//         int s4 = rand() * 2 / RAND_MAX + 1;

      ::i32_rectangle rcTrackBox;

      rcTrackBox.left   = 1;
      rcTrackBox.top    = 1;
      rcTrackBox.right  = cx1 - 1 - rcTrackBox.left;
      rcTrackBox.bottom = cy1 - 1 - rcTrackBox.top;

      ::i32_rectangle rcTrackBox2;

      rcTrackBox2.left   = 0;
      rcTrackBox2.top    = 0;
      rcTrackBox2.right  = cx1 - 1 - rcTrackBox2.left;
      rcTrackBox2.bottom = cy1 - 1 - rcTrackBox2.top;

      /*for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.Step();
         TrackDirection001(
            ct1.m_dDirection,
            ct1.m_dDirectionAddUp,
            ct1.m_rndgrowDirectionLatency);
         ct1.m_dCos = ::cos(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_dSin = ::sin(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_pointColorTrack.x += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dCos;
         ct1.m_pointColorTrack.y += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dSin;
         Constraint001(
            ct1.m_pointColorTrack,
            rcTrackBox,
            rcTrackBox2,
            ct1.m_dDirection);
         ct1.m_dSize = rand() * 5 / RAND_MAX + 1;
      }*/

      StepGrow034(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      /*StepGrow001(
         m_color2,
         m_iGrowColor2,
         m_iGrowMax2);

      StepGrow001(
         m_color3,
         m_iGrowColor3,
         m_iGrowMax3);

      StepGrow001(
         m_color4,
         m_iGrowColor4,
         m_iGrowMax4);*/

      ::color::color colorStrong1 = m_color;
      ::color::color colorStrong3 = m_color2;
      ::color::color colorStrong5 = m_color3;
      ::color::color colorStrong7 = m_color4;
      ::color::color colorStrong2;
      ::color::color colorStrong4;
      ::color::color colorStrong6;
      ::color::color colorStrong8;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.3;
         dS = 0.1;
         colorStrong2.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong3.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.9;
         colorStrong4.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong5.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong6.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong7.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong8.set_hls(dH, dL, dS);
      }


//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

//         ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      if(m_bGrowColor0)
      {
         //pdraw2dgraphicsImage1->fill_rectangle(0, 0, cx1, cy1, colorStrong1.get_rgb() | (255 << 24));
      }

      // ::draw2d::graphics_pointer pdraw2dgraphicsImage3;
      //pdraw2dgraphicsImage3->CreateCompatibleDC(nullptr);
      //pdraw2dgraphicsImage3->set(pimage3->m_hbitmap);

      //   pimage3->stretch(imageBuffer);

      //   pimage3->Paste(pimage1);

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
//         int c4 = rand() * 10 / RAND_MAX + 1;
















      /*   m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 1)
      {
         m_dAngleOffsetAddUp = (5.1 * rand() / RAND_MAX) - 2.05;
      }
      ::f64 dOffset3 = (1.0 * rand() / RAND_MAX) - .5;
      m_dAngleOffset += minimum(10.0, minimum(2.0, m_dAngleOffsetAddUp + dOffset3));
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

      ::f64 dAngleOffset = m_dAngleOffset;
      ::f64 dAngle;
      if(m_rndgrowAngleOffsetLatency.i > 50)
      {
         //dAngle = 10.111 + dAngleOffset;
         dAngle = m_dAngleOffset;
      }
      else
      {

         //dAngle = -10.111 - dAngleOffset;
         dAngle = -m_dAngleOffset;
      }
      pimage2->rotate(pimage1, dAngle, 0.95);*/
























      //pimage2->rotate(pimage1, dAngle, 1.009);
      //pimage2->Paste(pimage1);
      //pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4, m_color & ::opacity(bA));


      // top
      /*   pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong1 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
         // left
         pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong3 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong4 & ::opacity(bA));
         // bottom
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong5 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong6 & ::opacity(bA));
         // right
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong7 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong8 & ::opacity(bA));*/

      // top1
      auto ppen1 = createø < ::draw2d::pen > ();
      ppen1->create_solid(1, colorStrong1.opaque());
      auto ppenWhite = createø < ::draw2d::pen > ();
      ppenWhite->create_solid(3, argb(255, 205, 205, 205));
      int margin1 = 10;
//         int margin2 = cy1 / 2;
      int w = cy1 / 3;

      int delta = 5;


      int imax = cx1 - margin1;
      int jmax = cx1 / 2;
      int rmax = jmax * RAND_MAX;
      int rhalf = RAND_MAX / 2;
      int j = 0;
      int r1 = 0;
      int r2 = 0;


      int offset;
      int i;
      for(i = margin1; i < jmax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 1 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 2 / rmax;
         }
         m_pointa[i].x = i;
         offset = r1 + r2 + ((rand() - rhalf) * j * delta / rmax);
         m_pointa[i].y = maximum(- j * w, minimum( j * w, m_pointa[i].y + offset));
         j++;
      }
      for(; i < imax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 1 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 2 / rmax;
         }
         m_pointa[i].x = i;
         offset = r1 + r2 + ((rand() - rhalf) * j * delta / rmax);
         m_pointa[i].y = maximum(- j * w, minimum( j * w, m_pointa[i].y + offset));
         j--;
      }
      
      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

      pdraw2dgraphicsImage1->set(ppenWhite);
      //pdraw2dgraphicsImage1->set_current_point(m_pointa[margin1].x, m_pointa[margin1].y);
      //for(i = margin1; i < imax; i++)
      //{
         pdraw2dgraphicsImage1->polyline(&m_pointa[margin1], imax-margin1-1);
      //}
      pdraw2dgraphicsImage1->set(ppen1);
      //pdraw2dgraphicsImage1->set_current_point(m_pointa[margin1].x, m_pointa[margin1].y);
      //for(i = margin1; i < imax; i++)
      //{
         pdraw2dgraphicsImage1->polyline(&m_pointa[margin1], imax-margin1-1);
      //}

      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1, cy1 }, argb(10, 34, 34, 34));

      /*
         pdraw2dgraphicsImage1->set_current_point(margin1, cy1 - margin2);

         for(i = margin1; i < jmax; i++)
         {
            pdraw2dgraphicsImage1->line_to(i, cy1 - margin2 + ((rand() - rhalf) * j * w / rmax));
            j++;
         }
         for(; i < imax; i++)
         {
            pdraw2dgraphicsImage1->line_to(i, cy1 - margin2 + ((rand() - rhalf) * j * w / rmax));
            j--;
         }

         pdraw2dgraphicsImage1->set_current_point(margin2, margin1);

         // vertical
         imax = cy1 - margin1;
         jmax = cy1 / 2;
         rmax = jmax * RAND_MAX;
         rhalf = RAND_MAX / 2;
         j = 0;
         r1 = 0;
         r2 = 0;
         for(i = margin1; i < jmax; i++)
         {
            if((i % 5) == 0)
            {
               r1 = (rand() - rhalf) * j * 3 / rmax;
            }
            if((i % 7) == 0)
            {
               r2 = (rand() - rhalf) * j * 5 / rmax;
            }
            pdraw2dgraphicsImage1->line_to(r1 + r2 + margin2 + ((rand() - rhalf) * j * w / rmax), i);
            j++;
         }
         for(; i < imax; i++)
         {
            if((i % 5) == 0)
            {
               r1 = (rand() - rhalf) * j * 3 / rmax;
            }
            if((i % 7) == 0)
            {
               r2 = (rand() - rhalf) * j * 5 / rmax;
            }
            pdraw2dgraphicsImage1->line_to(r1 + r2 + margin2 + ((rand() - rhalf) * j * w / rmax), i);
            j--;
         }

         pdraw2dgraphicsImage1->set_current_point(cx1 - margin2, margin1);

         for(i = margin1; i < jmax; i++)
         {
            pdraw2dgraphicsImage1->line_to(cx1 - margin2 + ((rand() - rhalf) * j * w / rmax), i);
            j++;
         }
         for(; i < imax; i++)
         {
            pdraw2dgraphicsImage1->line_to(cx1 - margin2 + ((rand() - rhalf) * j * w / rmax), i);
            j--;
         }*/

      //pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 * 2 / 3, cx1 / 2, 1, , bA);
      //pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 * 2 / 3, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));

      // top
      /* pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong2 & ::opacity(bA));
       pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
       // left
       pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong2 & ::opacity(bA));
       pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong2 & ::opacity(bA));
       // bottom
       pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong2 & ::opacity(bA));
       pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
       // right
       pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong2 & ::opacity(bA));
       pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong2 & ::opacity(bA));


      //   pdraw2dgraphicsImage1->fill_rectangle(0, 0, cx1 / 2, cy1 / 2, 0);*/
      /*   {
            ::draw2d::pen_pointer ppen1(get_app(), PS_SOLID, 0, colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush1(get_app(), colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen2(get_app(), PS_SOLID, 0, colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush2(get_app(), colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen3(get_app(), PS_SOLID, 0, colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush3(get_app(), colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen4(get_app(), PS_SOLID, 0, colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush4(get_app(), colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen5(get_app(), PS_SOLID, 0, colorStrong5.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush5(get_app(), colorStrong5.get_rgb() | (255 << 24));
            for(int i = 0; i < m_colortrack1a.get_size(); i++)
            {
               color_track1 & ct1 = m_colortrack1a[i];
               int x1 = ct1.m_pointColorTrack.x;
               int y1 = ct1.m_pointColorTrack.y;
               int d = ct1.m_dSize;
               switch(i % 5)
               {
               case 0:
                  {
                     pdraw2dgraphicsImage1->set(brush1);
                     pdraw2dgraphicsImage1->set(ppen1);
                  }
                  break;
               case 1:
                  {
                     pdraw2dgraphicsImage1->set(brush2);
                     pdraw2dgraphicsImage1->set(ppen2);
                  }
                  break;
               case 2:
                  {
                     pdraw2dgraphicsImage1->set(brush3);
                     pdraw2dgraphicsImage1->set(ppen3);
                  }
               case 3:
                  {
                     pdraw2dgraphicsImage1->set(brush4);
                     pdraw2dgraphicsImage1->set(ppen4);
                  }
               case 4:
                  {
                     pdraw2dgraphicsImage1->set(brush5);
                     pdraw2dgraphicsImage1->set(ppen5);
                  }
                  break;
               }
               pdraw2dgraphicsImage1->rectangle(x1, y1, x1 + d, y1 + d);
            }

         }*/

      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 0)
      {
         m_dAngleOffsetAddUp = (10.0 * rand() / RAND_MAX) - 5.0;
      }
      //m_dAngleOffset += m_dAngleOffsetAddUp;
      m_dAngleOffset = m_dAngleOffsetAddUp;
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

      //::f64 dAngleOffset = m_dAngleOffset;
      //::f64 dAngle;
      //if(m_iGrowColor >= 0)
      //{
      //   dAngle = 1.511 + dAngleOffset;
      //}
      //else
      //{

      //   dAngle = -1.511 - dAngleOffset;
      //}
      //pimage2->Rotate034(pimage1, dAngle, 0.95);


      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/
      auto ppixmapImage2=pimage2->map();
      ppixmapImage2->channel_multiply(127.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage1);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);


      }

      recta.add(rectangleX);

   }


   void visual_effect::RenderExpand8(i32_rectangle_array & recta)
   {
      main * pmain = helper_get_main();

      transition_effect * ptransitioneffect = pmain->get_transition_effect();

      gcom * pgcom = pmain->get_gcom();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         auto pimage1 = pgcom->get_image(e_image_temp1);
         auto ppixmapImage1=pimage1->map();
         m_color = ppixmapImage1->GetPixel(
                         pimage1->width() / 2,
                         pimage1->height() / 2);
      }



      ::i32_rectangle rectangleX = m_tool1.m_rectangleX;
      m_tool1.m_size.cx = rectangleX.width();
      m_tool1.m_size.cy = rectangleX.height();

//      auto psystem = m_papplication;

      //class imaging & imaging = psystem->imaging();


      ASSERT(pgcom->get_image(e_image_buffer) != nullptr);

      auto pimageBack = pgcom->get_image(e_image_back);
      auto pimage1 = pgcom->get_image(e_image_temp1);
      auto pimage2 = pgcom->get_image(e_image_temp2);
      auto pimage3 = pgcom->get_image(e_image_temp3);

      int cx1 = pimage1->width();
      int cy1 = pimage1->height();

      if(ptransitioneffect->m_ptool001->m_iStep == 1)
      {
         pimage2->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
         pimage3->create_as_descriptor({cx1, cy1}, m_pdraw2ddomain);
      }

//         int s1 = rand() * 1 / RAND_MAX + 1;
//         int s2 = rand() * 1 / RAND_MAX + 1;
//         int s3 = rand() * 2 / RAND_MAX + 1;
//         int s4 = rand() * 2 / RAND_MAX + 1;

      ::i32_rectangle rcTrackBox;

      rcTrackBox.left   = 1;
      rcTrackBox.top    = 1;
      rcTrackBox.right  = cx1 - 1 - rcTrackBox.left;
      rcTrackBox.bottom = cy1 - 1 - rcTrackBox.top;

      ::i32_rectangle rcTrackBox2;

      rcTrackBox2.left   = 0;
      rcTrackBox2.top    = 0;
      rcTrackBox2.right  = cx1 - 1 - rcTrackBox2.left;
      rcTrackBox2.bottom = cy1 - 1 - rcTrackBox2.top;

      /*for(int i = 0; i < m_colortrack1a.get_size(); i++)
      {
         color_track1 & ct1 = m_colortrack1a[i];
         ct1.m_rndgrowVelocity.Step();
         TrackDirection001(
            ct1.m_dDirection,
            ct1.m_dDirectionAddUp,
            ct1.m_rndgrowDirectionLatency);
         ct1.m_dCos = ::cos(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_dSin = ::sin(ct1.m_dDirection * M_PI / 180.0);
         ct1.m_pointColorTrack.x += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dCos;
         ct1.m_pointColorTrack.y += abs(ct1.m_rndgrowVelocity.i) * ct1.m_dSin;
         Constraint001(
            ct1.m_pointColorTrack,
            rcTrackBox,
            rcTrackBox2,
            ct1.m_dDirection);
         ct1.m_dSize = rand() * 5 / RAND_MAX + 1;
      }*/

      StepGrow001(
      m_color,
      m_iGrowColor,
      m_iGrowMax);

      StepGrow001(
      m_color2,
      m_iGrowColor2,
      m_iGrowMax2);

      StepGrow001(
      m_color3,
      m_iGrowColor3,
      m_iGrowMax3);

      StepGrow001(
      m_color4,
      m_iGrowColor4,
      m_iGrowMax4);

      ::color::color colorStrong1 = m_color;
      ::color::color colorStrong3 = m_color2;
      ::color::color colorStrong5 = m_color3;
      ::color::color colorStrong7 = m_color4;
      ::color::color colorStrong2;
      ::color::color colorStrong4;
      ::color::color colorStrong6;
      ::color::color colorStrong8;

      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong1.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong1.get_hls(dH, dL, dS);
         dL = 0.3;
         dS = 0.1;
         colorStrong2.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.9;
         dS = 0.7;
         colorStrong3.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong3.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.9;
         colorStrong4.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong5.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong5.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong6.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.7;
         dS = 0.8;
         colorStrong7.set_hls(dH, dL, dS);
      }
      {
         ::f64 dH;
         ::f64 dL;
         ::f64 dS;
         colorStrong7.get_hls(dH, dL, dS);
         dL = 0.5;
         dS = 0.9;
         colorStrong8.set_hls(dH, dL, dS);
      }


//            argb(255, rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX,
//            rand() * 255 / RAND_MAX);

//         ::u8 bA = 200;


#ifdef WINDOWS_DESKTOP
      //GdiFlush();
#endif

      //::f64 dmin = minimum(cx, cy);
      //::f64 dmax = maximum(cx, cy);abs

      if(m_bGrowColor0)
      {
         //pdraw2dgraphicsImage1->fill_rectangle(0, 0, cx1, cy1, colorStrong1.get_rgb() | (255 << 24));
      }

//         int c1 = rand() * 3 / RAND_MAX;
//         int c2 = rand() * 3 / RAND_MAX;
//         int c4 = rand() * 10 / RAND_MAX + 1;


      m_rndgrowAngleOffsetLatency.Step();
      if(m_rndgrowAngleOffsetLatency.i == 1)
      {
         m_dAngleOffsetAddUp = (5.1 * rand() / RAND_MAX) - 2.05;
      }
      ::f64 dOffset3 = (1.0 * rand() / RAND_MAX) - .5;
      m_dAngleOffset += minimum(10.0, minimum(2.0, m_dAngleOffsetAddUp + dOffset3));
      m_dAngleOffset = fmod(m_dAngleOffset, 360.0);

//         ::f64 dAngleOffset = m_dAngleOffset;
      //::f64 dAngle;
      //if(m_rndgrowAngleOffsetLatency.i > 50)
      //{
      //   //dAngle = 10.111 + dAngleOffset;
      //   dAngle = m_dAngleOffset;
      //}
      //else
      //{

      //   //dAngle = -10.111 - dAngleOffset;
      //   dAngle = -m_dAngleOffset;
      //}
      //pimage2->Rotate034(pimage1, dAngle, 1.09);
      //pimage2->rotate(pimage1, dAngle, 1.009);
      //pimage2->Paste(pimage1);
      //pdraw2dgraphicsImage1->fill_rectangle({ cxm - s1, cym - s2, s3, s4, m_color & ::opacity(bA));


      // top
      /*   pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong1 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
         // left
         pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong3 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong4 & ::opacity(bA));
         // bottom
         pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong5 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong6 & ::opacity(bA));
         // right
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong7 & ::opacity(bA));
         pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong8 & ::opacity(bA));*/

      // top1
      auto ppen1 = createø < ::draw2d::pen > ();
      ppen1->create_solid(1, colorStrong1.opaque());

      auto pdraw2dgraphicsImage1 = pimage1->acquire_graphics();

      pdraw2dgraphicsImage1->set(ppen1);
      int marginx = cx1 / 12;
      int marginy = cy1 * 5 / 11;
      int w = marginx * 2;
      ::f64_point pointLast(marginx, marginy);
      //pdraw2dgraphicsImage1->set_current_point(marginx, marginy);

      int imax = cx1 - marginx;
      int jmax = cx1 / 2;
      int rmax = jmax * RAND_MAX;
      int rhalf = RAND_MAX / 2;
      int j = 0;
      int r1 = 0;
      int r2 = 0;
      int i;
      for(i = marginx; i < jmax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pdraw2dgraphicsImage1->process_line(pointLast, ::f64_point(i, r1 + r2 + marginy + ((rand() - rhalf) * j * w / rmax)));
         j++;
      }
      for(; i < imax; i++)
      {
         if((i % 5) == 0)
         {
            r1 = (rand() - rhalf) * j * 3 / rmax;
         }
         if((i % 7) == 0)
         {
            r2 = (rand() - rhalf) * j * 5 / rmax;
         }
         pdraw2dgraphicsImage1->process_line(pointLast, ::f64_point(i, r1 + r2 + marginy + ((rand() - rhalf) * j * w / rmax)));
         j--;
      }

      pointLast.x = marginx;
      pointLast.y = cy1-marginy;
      //pdraw2dgraphicsImage1->set_current_point(marginx, cy1 - marginy);

      for(i = marginx; i < jmax; i++)
      {
         pdraw2dgraphicsImage1->process_line(pointLast, ::f64_point(i, cy1 - marginy + ((rand() - rhalf) * j * w / rmax)));
         j++;
      }
      for(; i < imax; i++)
      {
         pdraw2dgraphicsImage1->process_line(pointLast, ::f64_point(i, cy1 - marginy + ((rand() - rhalf) * j * w / rmax)));
         j--;
      }

      //pdraw2dgraphicsImage1->set_current_point(marginx, marginy);

      pointLast.x= marginx;
      pointLast.y = marginy;

      // vertical
      //   imax = cy1 - margin;
      jmax = cy1 / 2;
      rmax = jmax * RAND_MAX;
      rhalf = RAND_MAX / 2;
      j = 0;
      r1 = 0;
      r2 = 0;
      /* for(i = margin; i < jmax; i++)
       {
          if((i % 5) == 0)
          {
             r1 = (rand() - rhalf) * j * 3 / rmax;
          }
          if((i % 7) == 0)
          {
             r2 = (rand() - rhalf) * j * 5 / rmax;
          }
          pdraw2dgraphicsImage1->line_to(r1 + r2 + marginy + ((rand() - rhalf) * j * w / rmax), i);
          j++;
       }
       for(; i < imax; i++)
       {
          if((i % 5) == 0)
          {
             r1 = (rand() - rhalf) * j * 3 / rmax;
          }
          if((i % 7) == 0)
          {
             r2 = (rand() - rhalf) * j * 5 / rmax;
          }
          pdraw2dgraphicsImage1->line_to(r1 + r2 + marginy + ((rand() - rhalf) * j * w / rmax), i);
          j--;
       }*/

      /*
         pdraw2dgraphicsImage1->set_current_point(cx1 - margin, margin);

         for(i = margin; i < jmax; i++)
         {
            pdraw2dgraphicsImage1->line_to(cx1 - margin + ((rand() - rhalf) * j * w / rmax), i);
            j++;
         }
         for(; i < imax; i++)
         {
            pdraw2dgraphicsImage1->line_to(cx1 - margin + ((rand() - rhalf) * j * w / rmax), i);
            j--;
         }*/

      //pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 * 2 / 3, cx1 / 2, 1, , bA);
      //pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 * 2 / 3, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));

      // top
      /*pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1 / 2, 1, colorStrong2 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, 0, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
      // left
      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, 1, cy1 / 2, colorStrong2 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 / 2, 1, cy1 / 2 - 1, colorStrong2 & ::opacity(bA));
      // bottom
      pdraw2dgraphicsImage1->fill_rectangle({ 0, cy1 - 1, cx1 / 2, 1, colorStrong2 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 / 2, cy1 - 1, cx1 / 2 - 1, 1, colorStrong2 & ::opacity(bA));
      // right
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, 0, 1, cy1 / 2, colorStrong2 & ::opacity(bA));
      pdraw2dgraphicsImage1->fill_rectangle({ cx1 - 1, cy1 / 2, 1, cy1 / 2 - 1, colorStrong2 & ::opacity(bA));*/

      pdraw2dgraphicsImage1->fill_rectangle({ 0, 0, cx1, cy1 }, argb(10, 0, 0, 0));

      /*   {
            ::draw2d::pen_pointer ppen1(get_app(), PS_SOLID, 0, colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush1(get_app(), colorStrong1.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen2(get_app(), PS_SOLID, 0, colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush2(get_app(), colorStrong2.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen3(get_app(), PS_SOLID, 0, colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush3(get_app(), colorStrong3.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen4(get_app(), PS_SOLID, 0, colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush4(get_app(), colorStrong4.get_rgb() | (255 << 24));
            ::draw2d::pen_pointer ppen5(get_app(), PS_SOLID, 0, colorStrong5.get_rgb() | (255 << 24));
            ::draw2d::brush_pointer brush5(get_app(), colorStrong5.get_rgb() | (255 << 24));
            for(int i = 0; i < m_colortrack1a.get_size(); i++)
            {
               color_track1 & ct1 = m_colortrack1a[i];
               int x1 = ct1.m_pointColorTrack.x;
               int y1 = ct1.m_pointColorTrack.y;
               int d = ct1.m_dSize;
               switch(i % 5)
               {
               case 0:
                  {
                     pdraw2dgraphicsImage1->set(brush1);
                     pdraw2dgraphicsImage1->set(ppen1);
                  }
                  break;
               case 1:
                  {
                     pdraw2dgraphicsImage1->set(brush2);
                     pdraw2dgraphicsImage1->set(ppen2);
                  }
                  break;
               case 2:
                  {
                     pdraw2dgraphicsImage1->set(brush3);
                     pdraw2dgraphicsImage1->set(ppen3);
                  }
               case 3:
                  {
                     pdraw2dgraphicsImage1->set(brush4);
                     pdraw2dgraphicsImage1->set(ppen4);
                  }
               case 4:
                  {
                     pdraw2dgraphicsImage1->set(brush5);
                     pdraw2dgraphicsImage1->set(ppen5);
                  }
                  break;
               }
               pdraw2dgraphicsImage1->rectangle(x1, y1, x1 + d, y1 + d);
            }

         }*/



      /*imaging.bitmap_blend(
         pdraw2dgraphicsImage1,
         0, 0, cx1, cy1,
         pdraw2dgraphicsImage2,
         0, 0,
         50);*/

      auto ppixmapImage2 = pimage2->map();

      ppixmapImage2->channel_multiply(127.0 / 255.0, ::color::e_channel_opacity);

      {

         ::image::image_source imagesource(pimage2);

         auto rectangle = f64_rectangle_dimension(0, 0, cx1, cy1);

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImage1->draw(imagedrawing);

      }

      auto pdraw2dgraphicsImageBack = pimageBack->acquire_graphics();

      pdraw2dgraphicsImageBack->set_interpolation_mode(VISUAL_EFFECT_STRETCH_MODE);

      {

         ::image::image_source imagesource(pimage1);

         f64_rectangle rectangle(pimageBack->size());

         ::image::image_drawing_options imagedrawingoptions(rectangle);

         ::image::image_drawing imagedrawing(imagedrawingoptions, imagesource);

         pdraw2dgraphicsImageBack->draw(imagedrawing);

      }

      recta.add(rectangleX);

   }


} // namespace backimpact





